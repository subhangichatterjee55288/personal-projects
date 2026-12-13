"""
seeder.py  —  Training Phase Database Seeder
=============================================
Run ONCE on the server. Never runs again after training phase.

STEP 1 — Mine existing hand-written tests (free, no API):
  python seeder.py --existing ..\tests\ --db db\nextest_cache.db

STEP 2 — Seed from C++ source via Claude API:
  python seeder.py --input ..\src\ --db db\nextest_cache.db --dry-run
  python seeder.py --input ..\src\ --db db\nextest_cache.db

STEP 3 — Copy to laptops:
  Copy these 3 files to every machine:
    db\nextest_cache.db
    db\nextest_cache.faiss
    db\nextest_cache.hashmap.json

COST ESTIMATE for DoIP project (~50–80 functions):
  ~$0.50–1.50 USD total at Sonnet 4.6 pricing
  Run --dry-run first to see exact count before spending anything.
"""

import os, re, sys, json, time, argparse, pathlib
from typing import Optional

try:
    import anthropic
except ImportError:
    print("ERROR: pip install anthropic")
    sys.exit(1)

from nextest_db       import NexTestDB
from nextest_analyzer import (
    extract_functions, infer_asil, infer_coverage_tags, normalise_body
)

# ─── Config ────────────────────────────────────────────────────────────────────

CLAUDE_MODEL   = 'claude-sonnet-4-6'
MAX_OUT_TOKENS = 1200
CALL_PAUSE     = 0.4    # seconds between calls
MAX_RETRIES    = 3
BACKOFF        = 5      # doubles each retry

# ─── Claude prompt (same format as nextest_router.py) ──────────────────────────

_SYSTEM = """You are an expert C++ unit test writer for the NexTest automotive framework.
Write production-quality tests with ISO 26262 awareness.

FORMAT:
UNIT_TEST(SuiteName, TestName)
{
    // brief comment
    ASSERT_EQ(functionName(args), expectedValue);
}

ASSERTIONS:
ASSERT_EQ(a,b)  ASSERT_NE(a,b)  ASSERT_TRUE(x)   ASSERT_FALSE(x)
ASSERT_LT(a,b)  ASSERT_GT(a,b)  ASSERT_LE(a,b)   ASSERT_GE(a,b)
ASSERT_NEAR(a,b,0.001)   ASSERT_THROW(stmt,ExcType)   ASSERT_NO_THROW(stmt)

STRICT RULES:
1. Raw C++ only — no markdown, no backticks, no #include, no main()
2. Exactly 4 tests: NominalCase, ZeroInput, BoundaryMax, NegativeInput
3. Suite name = function name exactly
4. ASSERT_NEAR for float/double  |  ASSERT_TRUE/FALSE for bool
5. ASIL-C/D: include fault/out-of-range safety test
6. MC/DC: cover each &&/|| sub-expression independently"""


def _build_prompt(fn: dict) -> str:
    asil     = infer_asil(fn['name'], 'doip')
    coverage = infer_coverage_tags(fn['body'])
    hints    = []
    if 'MC/DC'          in coverage: hints.append('MC/DC detected — cover each &&/|| independently.')
    if asil in ('C','D'):            hints.append(f'ASIL-{asil} — include fault/out-of-range safety test.')
    if 'floating-point' in coverage: hints.append('Use ASSERT_NEAR for float/double.')
    if 'exception'      in coverage: hints.append('Include ASSERT_THROW for exception paths.')
    block = ('\nSPECIAL:\n' + '\n'.join(f'- {h}' for h in hints)) if hints else ''
    return (f"Generate exactly 4 NexTest unit tests.{block}\n\n"
            f"FUNCTION:\n{fn['body']}\n\nRaw C++ only.")


# ─── Terminal helpers ───────────────────────────────────────────────────────────

def _c(col, t):
    m = {'g':'\033[92m','a':'\033[93m','r':'\033[91m',
         'b':'\033[94m','e':'\033[90m','bold':'\033[1m'}
    return m.get(col,'')+str(t)+'\033[0m'
def _ts(): return _c('e', time.strftime('%H:%M:%S'))
def ok(m):   print(f"  {_ts()}  {_c('g','[OK ]')}  {m}")
def info(m): print(f"  {_ts()}  {_c('b','[-- ]')}  {m}")
def warn(m): print(f"  {_ts()}  {_c('a','[!! ]')}  {m}")
def err(m):  print(f"  {_ts()}  {_c('r','[ERR]')}  {m}")

def banner():
    print()
    print(_c('b','  ╔══════════════════════════════════════╗'))
    print(_c('b','  ║')+_c('bold','  NexTest Seeder — Training Phase     ')+_c('b','║'))
    print(_c('b','  ║')+_c('e','  Server · Claude API · One-time run  ')+_c('b','║'))
    print(_c('b','  ╚══════════════════════════════════════╝'))
    print()


# ─── Existing test miner ────────────────────────────────────────────────────────

_TEST_RE = re.compile(
    r'(?:UNIT_TEST|TEST_F?|GTEST_TEST)\s*\(\s*(\w+)\s*,\s*\w+\s*\)\s*\{',
    re.MULTILINE
)


def mine_existing(test_dirs: list, db: NexTestDB) -> int:
    """
    Read hand-written test files and store each test block in the DB.
    These become high-quality Layer 1/2 cache entries immediately — no API cost.
    """
    files = []
    for d in test_dirs:
        p = pathlib.Path(d)
        files += [p] if p.is_file() else (
            list(p.rglob('*test*.cpp')) +
            list(p.rglob('*Test*.cpp')) +
            list(p.rglob('*_spec.cpp'))
        )

    stored = 0
    for fpath in files:
        info(f"Mining: {fpath.name}")
        src = fpath.read_text(errors='replace')

        for m in _TEST_RE.finditer(src):
            suite = m.group(1)
            start = m.start()
            lines, depth = [], 0
            for line in src[start:start+1200].splitlines():
                lines.append(line)
                depth += line.count('{') - line.count('}')
                if depth <= 0 and len(lines) > 1:
                    break
            snippet = '\n'.join(lines)

            # Synthesise minimal fn dict so we can compute hash + embed
            fake_body = f'void {suite}(){{}}'
            fake_fn   = {'name': suite, 'ret_type': 'void', 'body': fake_body}

            db.store(
                fake_fn, snippet,
                model='hand_written', source=str(fpath),
                asil=infer_asil(suite, 'doip'),
                coverage_tags=infer_coverage_tags(snippet)
            )
            stored += 1

        ok(f"  {fpath.name} → {stored} entries stored so far")
    return stored


# ─── Claude API caller ──────────────────────────────────────────────────────────

class ClaudeClient:
    def __init__(self, api_key: str):
        self.client   = anthropic.Anthropic(api_key=api_key)
        self.tok_in   = 0
        self.tok_out  = 0
        self.calls    = 0
        self.failures = 0

    def generate(self, fn: dict) -> Optional[str]:
        for attempt in range(1, MAX_RETRIES + 1):
            try:
                r = self.client.messages.create(
                    model=CLAUDE_MODEL, max_tokens=MAX_OUT_TOKENS,
                    system=_SYSTEM,
                    messages=[{'role': 'user', 'content': _build_prompt(fn)}]
                )
                self.tok_in  += r.usage.input_tokens
                self.tok_out += r.usage.output_tokens
                self.calls   += 1
                return r.content[0].text.strip()
            except anthropic.RateLimitError:
                wait = BACKOFF * (2 ** (attempt-1))
                warn(f"Rate limit — waiting {wait}s (attempt {attempt}/{MAX_RETRIES})")
                time.sleep(wait)
            except Exception as e:
                err(f"API error: {e}")
                self.failures += 1
                return None
        self.failures += 1
        return None

    def cost_str(self) -> str:
        cost = (self.tok_in/1e6)*3.0 + (self.tok_out/1e6)*15.0
        return (f"calls={self.calls} failed={self.failures} "
                f"tokens_in={self.tok_in:,} tokens_out={self.tok_out:,} "
                f"est_cost=${cost:.4f}")


# ─── Main ──────────────────────────────────────────────────────────────────────

def main():
    banner()
    ap = argparse.ArgumentParser(description='NexTest Seeder')
    ap.add_argument('--input',     nargs='+', default=[], help='C++ source files/dirs')
    ap.add_argument('--existing',  nargs='+', default=[], help='Hand-written test dirs')
    ap.add_argument('--db',        default='db/nextest_cache.db', help='DB path')
    ap.add_argument('--dry-run',   action='store_true', help='Count only, no API calls')
    ap.add_argument('--export',    help='Export DB to JSONL after seeding')
    ap.add_argument('--recursive', action='store_true', help='Recurse into subdirs')
    args = ap.parse_args()

    db = NexTestDB(args.db)

    # ── Export only ───────────────────────────────────────────────────────────
    if args.export and not args.input and not args.existing:
        db.export_jsonl(args.export)
        db.close(); return

    # ── Mine existing hand-written tests first (free) ─────────────────────────
    if args.existing:
        info('=== Mining hand-written tests (no API cost) ===')
        n = mine_existing(args.existing, db)
        ok(f'Mined {n} test entries → stored in DB')

    # ── Collect C/C++ files ─────────────────────────────────────

    SUPPORTED_EXTS = {'.c', '.h', '.cpp', '.hpp'}

    cpp_files = []

    for path in args.input:
        p = pathlib.Path(path)

        if p.is_file():
            if p.suffix.lower() in SUPPORTED_EXTS:
                cpp_files.append(p)

        elif p.is_dir():
            walker = p.rglob('*') if args.recursive else p.glob('*')

            for f in walker:
                if f.is_file() and f.suffix.lower() in SUPPORTED_EXTS:
                    cpp_files.append(f)

        if not cpp_files:
            if args.existing:
                s = db.stats()
                ok(f"Done. DB total: {s['total']} entries | FAISS vectors: {s['faiss_vectors']}")
            else:
                err('No input files. Use --input <dir> and/or --existing <dir>')
            db.close(); return

        # ── Extract functions, skip already cached ────────────────────────────────
    import hashlib
    info(f'=== Scanning {len(cpp_files)} C++ file(s) ===')
    to_seed = []

    for fpath in cpp_files:
        src  = fpath.read_text(errors='replace')
        fns  = extract_functions(src)
        skip = 0
        for fn in fns:
            norm = normalise_body(fn['body'])
            h    = hashlib.sha256(norm.encode()).hexdigest()
            exists = db._conn.execute(
                "SELECT 1 FROM functions WHERE fn_hash=?", (h,)
            ).fetchone()
            if exists:
                skip += 1
            else:
                to_seed.append((fn, fpath))
        info(f"  {fpath.name}: {len(fns)} functions ({skip} already cached, {len(fns)-skip} new)")

    info(f'Total to seed: {len(to_seed)} new functions')

    # ── Cost estimate ─────────────────────────────────────────────────────────
    est_tokens = len(to_seed) * 900
    est_cost   = (est_tokens / 1e6) * 18
    info(f'Estimated cost: ${est_cost:.2f} USD (~{est_tokens:,} tokens)')

    if args.dry_run:
        info('DRY RUN — no API calls made. Remove --dry-run to proceed.')
        db.close(); return

    if not to_seed:
        ok('Nothing new to seed — DB already up to date')
        db.close(); return

    # ── Confirm ───────────────────────────────────────────────────────────────

    if os.environ.get("SEED_METADATA_ONLY") == "1":

        info("Metadata-only seeding mode")

        for fn, fpath in to_seed:

            db.store(
                fn,
                f"FUNCTION:{fn['name']}",
                model="metadata_only",
                source=str(fpath),
                asil=infer_asil(fn['name'], 'doip'),
                coverage_tags=infer_coverage_tags(fn['body'])
            )

        ok(f"Stored {len(to_seed)} functions without Claude")

        db.close()
        return


    if len(to_seed) > 30:
        ans = input(
            f"\n  Seed {len(to_seed)} functions via Claude API (~${est_cost:.2f})? [y/N] "
        )

    # ── API key ───────────────────────────────────────────────────────────────
    api_key = os.environ.get('ANTHROPIC_API_KEY', '').strip()
    if not api_key:
        api_key = input('  ANTHROPIC_API_KEY: ').strip()
    if not api_key:
        err('No API key.'); db.close(); return

    claude = ClaudeClient(api_key)

    # ── Seed loop ─────────────────────────────────────────────────────────────
    info(f'=== Seeding {len(to_seed)} functions ===')
    success = failed = 0

    for i, (fn, fpath) in enumerate(to_seed, 1):
        info(f"[{i}/{len(to_seed)}] {fn['name']}  ({fpath.name})")
        result = claude.generate(fn)

        if result:
            db.store(fn, result,
                     model=CLAUDE_MODEL, source=str(fpath),
                     asil=infer_asil(fn['name'], 'doip'),
                     coverage_tags=infer_coverage_tags(fn['body']))
            ok(f"  Stored: {fn['name']}")
            success += 1
        else:
            warn(f"  Failed: {fn['name']}")
            failed += 1

        time.sleep(CALL_PAUSE)

        if i % 20 == 0:
            info(f'  Progress: {i}/{len(to_seed)} | {claude.cost_str()}')

    # ── Final report ──────────────────────────────────────────────────────────
    print()
    ok(f'Seeding complete: {success} stored, {failed} failed')
    info(claude.cost_str())
    s = db.stats()
    info(f"DB total: {s['total']} entries | FAISS vectors: {s['faiss_vectors']}")
    info(f"By ASIL: {s['by_asil']}")

    if args.export:
        db.export_jsonl(args.export)

    print()
    print('  Next: copy these 3 files to every developer laptop:')
    print(f'    {args.db}')
    print(f'    {args.db.replace(".db",".faiss")}')
    print(f'    {args.db.replace(".db",".hashmap.json")}')
    print()

    db.close()


if __name__ == '__main__':
    main()
