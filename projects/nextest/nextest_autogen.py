"""
nextest_autogen_v4.py  —  Runtime Test Generator
==================================================
Main entry point. Runs on laptop/CI after DB is seeded.
No internet. No server. No Claude API at runtime.

USAGE:
  python nextest_autogen_v4.py --input ..\src\doip_client.cpp
  python nextest_autogen_v4.py --input ..\src\ --recursive
  python nextest_autogen_v4.py --stats
  python nextest_autogen_v4.py --input ..\src\ --db custom\path\nextest_cache.db

DECISION PER FUNCTION:
  Layer 1 — exact hash hit   → return tests (<1 sec)
  Layer 2 — FAISS pattern    → adapt tests (<2 sec)
  Layer 3 — local LLM        → generate + write back to DB
    ├── phi3:mini             complexity ≤3      (~15–20 sec)
    ├── qwen3:8b              complexity 4–8     (~40–60 sec)
    └── qwen2.5-coder         complexity >8+ASIL C/D  (~60–90 sec)
"""

import os, sys, time, json, argparse, pathlib
from typing import Optional

from nextest_analyzer import extract_functions, analyse, infer_asil
from nextest_db       import NexTestDB, CacheResult
from nextest_router   import route_model, call_ollama, validate, check_ollama

# ─── Config ────────────────────────────────────────────────────────────────────

DB_PATH    = 'db/nextest_cache.db'
OUTPUT_DIR = 'generated'
DOMAIN     = 'doip'   # affects ASIL keyword matching

# ─── Terminal helpers ───────────────────────────────────────────────────────────

def _c(col, t):
    m={'g':'\033[92m','a':'\033[93m','r':'\033[91m',
       'b':'\033[94m','cy':'\033[96m','e':'\033[90m','bold':'\033[1m'}
    return m.get(col,'')+str(t)+'\033[0m'
def _ts(): return _c('e', time.strftime('%H:%M:%S'))
def ok(m):   print(f"  {_ts()}  {_c('g','[OK ]')}  {m}")
def info(m): print(f"  {_ts()}  {_c('b','[-- ]')}  {m}")
def warn(m): print(f"  {_ts()}  {_c('a','[!! ]')}  {m}")
def err(m):  print(f"  {_ts()}  {_c('r','[ERR]')}  {m}")

def banner():
    print()
    print(_c('cy','  ╔════════════════════════════════════════════╗'))
    print(_c('cy','  ║')+_c('bold','  NexTest v4 — DoIP Test Generator        ')+_c('cy','║'))
    print(_c('cy','  ║')+_c('e','  DB cache → FAISS → Phi3 → Qwen3 → Coder')+_c('cy','║'))
    print(_c('cy','  ╚════════════════════════════════════════════╝'))
    print()


# ─── Per-file processor ─────────────────────────────────────────────────────────

def process_file(fpath: pathlib.Path, db: NexTestDB,
                 available_models: list) -> dict:
    """
    Process one C++ file through all three layers.
    Returns stats dict for the session report.
    """
    info(f'Processing: {fpath.name}')
    source = fpath.read_text(errors='replace')
    fns    = extract_functions(source)

    if not fns:
        warn(f'  No testable functions found in {fpath.name}')
        return {}

    info(f'  Found {len(fns)} functions')

    stats = {
        'total': len(fns),
        'exact': 0, 'pattern': 0,
        'llm_fast': 0, 'llm_primary': 0, 'llm_deep': 0,
        'failed': 0, 'time_saved_sec': 0
    }
    all_tests = []
    t_start   = time.time()

    from nextest_router import MODEL_FAST, MODEL_DEEP

    for fn in fns:
        fn_start  = time.time()
        enriched  = analyse(fn, DOMAIN)
        complexity = enriched['complexity']
        asil       = enriched['asil']
        coverage   = enriched['coverage_tags']

        info(f"  {fn['name']:<40} [complexity={complexity} ASIL={asil}]")

        # ── Layer 1 + 2: DB lookup ─────────────────────────────────────────
        result = db.lookup(fn)

        if result.hit:
            if result.match_type == 'exact':
                ok(f'    Cache EXACT  ← {result.source_fn}')
                stats['exact']          += 1
                stats['time_saved_sec'] += 50
            else:
                ok(f'    Cache PATTERN ← {result.source_fn} (cosine={result.score:.2f})')
                if result.adapted:
                    info(f'    (name adapted: {result.source_fn} → {fn["name"]})')
                stats['pattern']        += 1
                stats['time_saved_sec'] += 35
            test_code = result.test_code

        else:
            # ── Layer 3: Local LLM ─────────────────────────────────────────
            if not available_models:
                warn(f'    No Ollama models available — skipping {fn["name"]}')
                stats['failed'] += 1
                continue

            model = route_model(fn, available_models)

            # Pass near-miss context to LLM if Layer 2 found something close
            near_miss = ''
            if result.best_miss_score > 0.60:
                # Re-query DB to get the near-miss test code for context
                from nextest_analyzer import normalise_body
                import hashlib
                vec_result = db.lookup(fn)   # will miss again but gives us best_miss_score
                # Get the actual near-miss content from DB
                candidates = db._faiss.search(
                    db._embed(normalise_body(fn['body'])), top_k=1
                )
                if candidates:
                    match_hash, _ = candidates[0]
                    row = db._conn.execute(
                        "SELECT test_code FROM functions WHERE fn_hash=?",
                        (match_hash,)
                    ).fetchone()
                    if row:
                        near_miss = row[0]

            test_code = call_ollama(fn, model, near_miss_context=near_miss)

            if not test_code:
                warn(f'    FAILED: {fn["name"]}')
                stats['failed'] += 1
                continue

            # Validate before storing
            passed, reason = validate(test_code, fn, str(fpath))
            if not passed:
                warn(f'    Validation failed ({reason}) — retrying once')
                test_code = call_ollama(fn, model)
                if test_code:
                    passed, reason = validate(test_code, fn, str(fpath))

            if not passed:
                warn(f'    Still invalid — storing anyway, flag for review')

            # Write back to DB — makes future identical/similar functions cache hits
            db.store(fn, test_code,
                     model=model, source='local_llm',
                     asil=asil, coverage_tags=coverage)
            ok(f'    Generated via {model} + written to DB')

            if model == MODEL_FAST:   stats['llm_fast']    += 1
            elif model == MODEL_DEEP: stats['llm_deep']    += 1
            else:                     stats['llm_primary'] += 1

        elapsed = time.time() - fn_start
        all_tests.append(
            f'\n// ── {fn["name"]:<40} '
            f'[ASIL={asil} complexity={complexity} '
            f'source={result.match_type if result.hit else model}] '
            f'[{elapsed:.1f}s]\n'
            f'{test_code}\n'
        )

    if not all_tests:
        return stats

    # ── Write output file ──────────────────────────────────────────────────
    os.makedirs(OUTPUT_DIR, exist_ok=True)
    out_path     = os.path.join(OUTPUT_DIR, fpath.stem + '_generated_tests.cpp')
    total_elapsed = time.time() - t_start
    llm_total    = stats['llm_fast'] + stats['llm_primary'] + stats['llm_deep']

    header = (
        f'// NexTest v4 — Auto-generated\n'
        f'// Source:     {fpath.name}\n'
        f'// Generated:  {time.strftime("%Y-%m-%d %H:%M:%S")}\n'
        f'// Functions:  {len(fns)} total\n'
        f'//   Exact hits:   {stats["exact"]}\n'
        f'//   Pattern hits: {stats["pattern"]}\n'
        f'//   LLM calls:    {llm_total}\n'
        f'//   Failed:       {stats["failed"]}\n'
        f'// Time:       {total_elapsed:.0f}s total | '
        f'~{stats["time_saved_sec"]//60}min saved by cache\n'
        f'// {"="*60}\n'
        f'#include "{fpath.name}"\n\n'
    )
    #pathlib.Path(out_path).write_text(header + '\n'.join(all_tests), encoding='utf-8')
    pathlib.Path(out_path).write_text(header + '\n'.join(all_tests), encoding='utf-8')
    ok(f'  Written → {out_path}')
    return stats


# ─── Main ──────────────────────────────────────────────────────────────────────

def main():
    banner()
    ap = argparse.ArgumentParser(description='NexTest v4 — DoIP test generator')
    ap.add_argument('--input',     help='C++ file or directory')
    ap.add_argument('--recursive', action='store_true')
    ap.add_argument('--db',        default=DB_PATH, help='Path to nextest_cache.db')
    ap.add_argument('--stats',     action='store_true', help='Show DB stats and exit')
    args = ap.parse_args()

    # ── Load DB ───────────────────────────────────────────────────────────────
    if not pathlib.Path(args.db).exists():
        err(f'Database not found: {args.db}')
        err('Run seeder.py first to create it.')
        sys.exit(1)

    db = NexTestDB(args.db)
    s  = db.stats()
    info(f"DB: {s['total']} entries | FAISS: {s['faiss_vectors']} vectors | "
         f"avg complexity: {s['avg_complexity']}")
    info(f"By model: {s['by_model']}")
    info(f"By ASIL:  {s['by_asil']}")

    if args.stats:
        db.close(); return

    if not args.input:
        ap.print_help(); db.close(); return

    # ── Check Ollama ──────────────────────────────────────────────────────────
    available = check_ollama()
    if not available:
        warn('Ollama not running or no models installed.')
        warn('Cache hits still work. LLM calls will fail.')
        warn('Start Ollama: ollama serve')
    else:
        info(f'Ollama models: {available}')
        from nextest_router import MODEL_FAST, MODEL_PRIMARY, MODEL_DEEP
        for m in [MODEL_FAST, MODEL_PRIMARY, MODEL_DEEP]:
            if m not in available:
                warn(f'  {m} not installed → ollama pull {m}')

    # ── Collect files ─────────────────────────────────────────────────────────
    p = pathlib.Path(args.input)
    if p.is_file():
        files = [p]
    elif args.recursive:
        files = list(p.rglob('*.cpp')) + list(p.rglob('*.hpp'))
    else:
        files = list(p.glob('*.cpp')) + list(p.glob('*.hpp'))

    if not files:
        err(f'No .cpp/.hpp files found in {args.input}')
        db.close(); return

    info(f'Files to process: {len(files)}')

    # ── Process ───────────────────────────────────────────────────────────────
    totals = {k: 0 for k in
              ['total','exact','pattern','llm_fast','llm_primary','llm_deep',
               'failed','time_saved_sec']}

    for fpath in files:
        s = process_file(fpath, db, available)
        for k in totals:
            totals[k] += s.get(k, 0)

    # ── Summary ───────────────────────────────────────────────────────────────
    print()
    total    = totals['total']
    hits     = totals['exact'] + totals['pattern']
    hit_rate = (hits / total * 100) if total else 0
    llm_total = totals['llm_fast'] + totals['llm_primary'] + totals['llm_deep']

    ok(f'Done: {total} functions processed')
    ok(f'Cache hit rate: {hit_rate:.0f}%  '
       f'({totals["exact"]} exact + {totals["pattern"]} pattern)')
    ok(f'LLM calls: {llm_total}  '
       f'(fast={totals["llm_fast"]} primary={totals["llm_primary"]} '
       f'deep={totals["llm_deep"]})')
    ok(f'Failed: {totals["failed"]}')
    ok(f'Time saved by cache: ~{totals["time_saved_sec"]//60} min')

    if total > 0 and hit_rate < 30:
        warn('Hit rate < 30% — run seeder.py on more of your codebase to improve')
    elif total > 0 and hit_rate >= 70:
        ok('Strong hit rate — DB well matched to your codebase')

    # Save session report
    report_path = os.path.join(OUTPUT_DIR, 'generation_report.json')
    os.makedirs(OUTPUT_DIR, exist_ok=True)
    with open(report_path, 'w') as f:
        json.dump({
            **totals,
            'hit_rate_pct': round(hit_rate, 1),
            'timestamp': time.strftime('%Y-%m-%d %H:%M:%S')
        }, f, indent=2)
    info(f'Report saved → {report_path}')

    db.close()


if __name__ == '__main__':
    main()

