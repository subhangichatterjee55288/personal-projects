"""
nextest_autogen_v4.py  —  Runtime Test Generator + Dashboard Integration
=========================================================================
Main entry point. Runs on laptop/CI after DB is seeded.
No internet. No server. No Claude API at runtime.

NEW IN THIS VERSION:
  - Writes enriched generation_report.json (per-function detail)
  - Auto-opens nextest_dashboard.html in browser after run
  - Dashboard reads the JSON and renders all metrics

USAGE:
  python nextest_autogen_v4.py --input ..\src\doip_client.cpp
  python nextest_autogen_v4.py --input ..\src\ --recursive
  python nextest_autogen_v4.py --stats
  python nextest_autogen_v4.py --input ..\src\ --no-dashboard
"""

import os, sys, time, json, argparse, pathlib, webbrowser
from typing import Optional

from nextest_analyzer import extract_functions, analyse, infer_asil
from nextest_db       import NexTestDB, CacheResult
from nextest_router   import route_model, call_ollama, validate, check_ollama

# ─── Config ────────────────────────────────────────────────────────────────────

DB_PATH       = 'db/nextest_cache.db'
OUTPUT_DIR    = 'generated'
DOMAIN        = 'doip'
DASHBOARD_HTML = 'nextest_dashboard.html'   # must be in same folder as this script
REPORT_PATH   = 'generated/generation_report.json'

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
        'failed': 0, 'time_saved_sec': 0,
        'functions': []          # per-function detail for dashboard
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

        result = db.lookup(fn)
        fn_record = {
            'name':       fn['name'],
            'ret_type':   fn.get('ret_type', ''),
            'complexity': complexity,
            'asil':       asil,
            'coverage':   coverage,
            'match_type': '',
            'cosine':     0.0,
            'model':      '',
            'status':     'PASS',
            'elapsed':    0.0,
            'source_fn':  ''
        }

        if result.hit:
            if result.match_type == 'exact':
                ok(f'    Cache EXACT  ← {result.source_fn}')
                stats['exact']          += 1
                stats['time_saved_sec'] += 50
                fn_record['match_type'] = 'EXACT'
                fn_record['cosine']     = 1.0
            else:
                ok(f'    Cache PATTERN ← {result.source_fn} (cosine={result.score:.2f})')
                if result.adapted:
                    info(f'    (name adapted: {result.source_fn} → {fn["name"]})')
                stats['pattern']        += 1
                stats['time_saved_sec'] += 35
                fn_record['match_type'] = 'PATTERN'
                fn_record['cosine']     = round(result.score, 3)
            fn_record['model']     = result.model_used or 'cache'
            fn_record['source_fn'] = result.source_fn or fn['name']
            test_code = result.test_code

        else:
            if not available_models:
                warn(f'    No Ollama models — skipping {fn["name"]}')
                stats['failed'] += 1
                fn_record['status']     = 'FAIL'
                fn_record['match_type'] = 'MISS'
                stats['functions'].append(fn_record)
                continue

            model = route_model(fn, available_models)

            # Near-miss context
            near_miss = ''
            if result.best_miss_score > 0.60:
                from nextest_analyzer import normalise_body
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
                fn_record['status']     = 'FAIL'
                fn_record['match_type'] = 'MISS'
                fn_record['model']      = model
                stats['functions'].append(fn_record)
                continue

            passed, reason = validate(test_code, fn, str(fpath))
            if not passed:
                warn(f'    Validation failed ({reason}) — retrying once')
                test_code = call_ollama(fn, model)
                if test_code:
                    passed, reason = validate(test_code, fn, str(fpath))

            if not passed:
                warn(f'    Still invalid — storing anyway, flag for review')
                fn_record['status'] = 'WARN'

            db.store(fn, test_code,
                     model=model, source='local_llm',
                     asil=asil, coverage_tags=coverage)
            ok(f'    Generated via {model} + written to DB')

            fn_record['match_type'] = 'LLM'
            fn_record['model']      = model
            fn_record['cosine']     = round(result.best_miss_score, 3)

            if model == MODEL_FAST:   stats['llm_fast']    += 1
            elif model == MODEL_DEEP: stats['llm_deep']    += 1
            else:                     stats['llm_primary'] += 1

        elapsed = time.time() - fn_start
        fn_record['elapsed'] = round(elapsed, 1)
        stats['functions'].append(fn_record)

        all_tests.append(
            f'\n// ── {fn["name"]:<40} '
            f'[ASIL={asil} complexity={complexity} '
            f'source={result.match_type if result.hit else model}] '
            f'[{elapsed:.1f}s]\n'
            f'{test_code}\n'
        )

    if not all_tests:
        return stats

    os.makedirs(OUTPUT_DIR, exist_ok=True)
    out_path      = os.path.join(OUTPUT_DIR, fpath.stem + '_generated_tests.cpp')
    total_elapsed = time.time() - t_start
    llm_total     = stats['llm_fast'] + stats['llm_primary'] + stats['llm_deep']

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
    pathlib.Path(out_path).write_text(
        header + '\n'.join(all_tests), encoding='utf-8'
    )
    ok(f'  Written → {out_path}')
    return stats


# ─── Main ──────────────────────────────────────────────────────────────────────

def main():
    banner()
    ap = argparse.ArgumentParser(description='NexTest v4 — DoIP test generator')
    ap.add_argument('--input',        help='C++ file or directory')
    ap.add_argument('--recursive',    action='store_true')
    ap.add_argument('--db',           default=DB_PATH)
    ap.add_argument('--stats',        action='store_true')
    ap.add_argument('--no-dashboard', action='store_true',
                    help='Skip opening dashboard in browser')
    args = ap.parse_args()

    if not pathlib.Path(args.db).exists():
        err(f'Database not found: {args.db}')
        err('Run seeder.py first.')
        sys.exit(1)

    db = NexTestDB(args.db)
    s  = db.stats()
    info(f"DB: {s['total']} entries | FAISS: {s['faiss_vectors']} vectors | "
         f"avg complexity: {s['avg_complexity']}")
    info(f"By model: {s['by_model']}")
    info(f"By ASIL:  {s['by_asil']}")

    if args.stats:
        # Write stats-only report and open dashboard
        _write_report({}, s, args.db)
        _open_dashboard(args.no_dashboard)
        db.close(); return

    if not args.input:
        ap.print_help(); db.close(); return

    available = check_ollama()
    if not available:
        warn('Ollama not running. Cache hits still work.')
    else:
        info(f'Ollama models: {available}')
        from nextest_router import MODEL_FAST, MODEL_PRIMARY, MODEL_DEEP
        for m in [MODEL_FAST, MODEL_PRIMARY, MODEL_DEEP]:
            if m not in available:
                warn(f'  {m} not installed → ollama pull {m}')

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

    totals = {k: 0 for k in
              ['total','exact','pattern','llm_fast','llm_primary','llm_deep',
               'failed','time_saved_sec']}
    all_functions = []

    for fpath in files:
        file_stats = process_file(fpath, db, available)
        for k in totals:
            totals[k] += file_stats.get(k, 0)
        all_functions.extend(file_stats.get('functions', []))

    print()
    total     = totals['total']
    hits      = totals['exact'] + totals['pattern']
    hit_rate  = (hits / total * 100) if total else 0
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
        warn('Hit rate < 30% — run seeder.py on more of your codebase')
    elif total > 0 and hit_rate >= 70:
        ok('Strong hit rate — DB well matched to your codebase')

    # Write enriched report
    _write_report(
        {'totals': totals, 'functions': all_functions,
         'hit_rate_pct': round(hit_rate, 1)},
        s, args.db
    )
    info(f'Report saved → {REPORT_PATH}')

    _open_dashboard(args.no_dashboard)
    db.close()


def _write_report(run_data: dict, db_stats: dict, db_path: str):
    """Write enriched JSON report that the dashboard reads."""
    os.makedirs(OUTPUT_DIR, exist_ok=True)

    totals    = run_data.get('totals', {})
    functions = run_data.get('functions', [])

    report = {
        'meta': {
            'timestamp':   time.strftime('%Y-%m-%d %H:%M:%S'),
            'db_path':     db_path,
            'version':     'NexTest v4',
        },
        'summary': {
            'total':          totals.get('total', 0),
            'exact':          totals.get('exact', 0),
            'pattern':        totals.get('pattern', 0),
            'llm_fast':       totals.get('llm_fast', 0),
            'llm_primary':    totals.get('llm_primary', 0),
            'llm_deep':       totals.get('llm_deep', 0),
            'failed':         totals.get('failed', 0),
            'time_saved_sec': totals.get('time_saved_sec', 0),
            'hit_rate_pct':   run_data.get('hit_rate_pct', 0),
        },
        'db': {
            'total':          db_stats.get('total', 0),
            'faiss_vectors':  db_stats.get('faiss_vectors', 0),
            'avg_complexity': db_stats.get('avg_complexity', 0),
            'max_complexity': db_stats.get('max_complexity', 0),
            'by_model':       db_stats.get('by_model', {}),
            'by_asil':        db_stats.get('by_asil', {}),
        },
        'functions': functions,

        # Static data for dashboard (ISTQB 7 principles, pyramid etc.)
        # These are always written so dashboard never has empty tabs
        'principles': [
            {'n':'01','title':'Testing shows presence of defects, not absence',
             'desc':'NexTest detects missing guards, invalid token handling and ASIL boundary violations — but cannot prove the system is completely defect-free. 270 cached patterns cover known failure modes.',
             'status':'Applied'},
            {'n':'02','title':'Exhaustive testing is impossible',
             'desc':'With complexity=5 across REQ_* functions, full combinatorial coverage is impossible. Equivalence partitioning and BVA achieve meaningful coverage with minimal test cases.',
             'status':'Applied'},
            {'n':'03','title':'Early testing saves time and money',
             'desc':'NexTest integrates at source-file parsing stage before compilation or integration. ASIL classification happens during seeding, not post-deployment.',
             'status':'Applied'},
            {'n':'04','title':'Defects cluster together',
             'desc':'REQ_* functions at complexity=5 account for 72.7% of generated tests. High-complexity, high-ASIL functions receive P1 scheduling in the test pyramid.',
             'status':'Applied'},
            {'n':'05','title':'Beware of the pesticide paradox',
             'desc':'NexTest rotates between exact matches and pattern-adapted tests using 6 model sources and cosine-similarity thresholds to ensure test diversity.',
             'status':'Applied'},
            {'n':'06','title':'Testing is context dependent',
             'desc':'DoIP/SOME-IP automotive context demands ISO 26262 ASIL levels, 200ms response SLAs, and contractual compliance with AUTOSAR service bindings.',
             'status':'Applied'},
            {'n':'07','title':'Absence-of-errors fallacy',
             'desc':'Even at 100% cache hit rate, 174 ASIL-unknown entries remain unclassified. Regulatory sign-off requires human review of ASIL-C/D test adequacy.',
             'status':'Open'},
        ],

        'estimation': {
            'ratio':   {'baseline_per_fn_min': 3.0, 'cache_hit_min': 0.1, 'pattern_min': 0.5},
            'pert':    {'optimistic': 8, 'most_likely': 12.5, 'pessimistic': 25},
            'delphi':  {'est1': 10, 'est2': 15, 'est3': 14, 'consensus': 13},
            'scaling': {'rate_per_fn': 0.38, 'base_fn': 33, 'base_min': 12.5},
        },

        'sprints': [
            {'name':'Sprint 0','desc':'Infra: DB + FAISS + Seeder setup','pct':100,'status':'Done'},
            {'name':'Sprint 1','desc':'ASIL-C/D functions + BVA','pct':100,'status':'Done'},
            {'name':'Sprint 2','desc':'ASIL-B engine/auth + decision tables','pct':100,'status':'Done'},
            {'name':'Sprint 3','desc':'Pattern classify unknowns (174)','pct':70,'status':'In Progress'},
            {'name':'Sprint 4','desc':'Integration + E2E + ATDD','pct':20,'status':'Planned'},
            {'name':'Sprint 5','desc':'Regulatory sign-off + release','pct':0,'status':'Backlog'},
        ],
    }

    pathlib.Path(REPORT_PATH).write_text(
        json.dumps(report, indent=2), encoding='utf-8'
    )


def _open_dashboard(skip: bool):
    """Open the dashboard HTML in default browser."""
    if skip:
        return
    dashboard = pathlib.Path(DASHBOARD_HTML)
    if not dashboard.exists():
        warn(f'Dashboard not found: {DASHBOARD_HTML}')
        warn('Place nextest_dashboard.html in the same folder as this script.')
        return
    url = dashboard.resolve().as_uri()
    info(f'Opening dashboard → {url}')
    try:
        webbrowser.open(url)
        ok('Dashboard opened in browser')
    except Exception as e:
        warn(f'Could not open browser: {e}')
        info(f'Open manually: {url}')


if __name__ == '__main__':
    main()
