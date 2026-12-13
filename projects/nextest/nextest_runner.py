"""
nextest_runner.py  —  Compile & Coverage Orchestrator
======================================================
Validates generated test files (compile check) and estimates
test coverage metrics without requiring a full build toolchain.

RESPONSIBILITIES:
  - g++ -fsyntax-only check on generated test files
  - Count UNIT_TEST / TEST / TEST_F blocks in generated output
  - Estimate line coverage from static analysis data
  - Detect missing test types (no boundary, no fault, no null-input)
  - Test pyramid compliance check
  - Return run metrics for the dashboard

TEST PYRAMID (ISTQB):
  Level 1 — Unit (component) tests           ← NexTest primary output
  Level 2 — Integration (component-integration) stubs  ← nextest_ftest_gen
  Level 3 — System / E2E                     ← manual / ATDD

TESTING QUADRANT (Brian Marick):
  Q1: Unit tests (automated, technology-facing)   → Level 1
  Q2: Functional ATDD (automated, business-facing)→ Level 2
  Q3: Exploratory (manual, business-facing)       → out of scope
  Q4: Non-functional (automated, tech-facing)     → static analysis
"""

import subprocess, re, json, os, pathlib, time
from typing import Optional

_UNIT_TEST_RE = re.compile(
    r'\b(?:UNIT_TEST|TEST|TEST_F|TEST_P)\s*\(\s*(\w+)\s*,\s*(\w+)\s*\)'
)
_ASSERT_RE = re.compile(
    r'\b(?:ASSERT_EQ|ASSERT_NE|ASSERT_TRUE|ASSERT_FALSE|ASSERT_NEAR|EXPECT_EQ)\s*\('
)
_NOMINAL_RE    = re.compile(r'(?i)nominal|happy.path|valid|basic')
_BOUNDARY_RE   = re.compile(r'(?i)boundary|bva|max|min|edge|limit')
_FAULT_RE      = re.compile(r'(?i)fault|negative|invalid|null|error|fail|zero')
_REGRESSION_RE = re.compile(r'// Regression')


def _find_gpp() -> Optional[str]:
    """Locate g++ on PATH (handles Windows MinGW and Linux)."""
    for candidate in ['g++', 'g++.exe',
                      r'C:\MinGW\bin\g++.exe',
                      r'C:\TDM-GCC-64\bin\g++.exe']:
        try:
            r = subprocess.run([candidate, '--version'],
                               capture_output=True, timeout=5)
            if r.returncode == 0:
                return candidate
        except (FileNotFoundError, subprocess.TimeoutExpired):
            continue
    return None


def compile_check(test_file: str, include_dirs: list = None) -> dict:
    """
    Run g++ -fsyntax-only on a generated test file.
    Returns {'ok': bool, 'errors': [str], 'warnings': [str], 'compiler': str}
    """
    gpp = _find_gpp()
    if not gpp:
        return {'ok': None, 'errors': [],
                'warnings': ['g++ not found — compile check skipped'],
                'compiler': None}

    includes = include_dirs or []
    cmd = [gpp, '-fsyntax-only', '-std=c++14',
           '-w',                          # suppress all warnings for speed
           ] + [f'-I{d}' for d in includes] + [test_file]

    try:
        r = subprocess.run(cmd, capture_output=True, text=True, timeout=30)
        errors   = [l for l in r.stderr.split('\n') if 'error:'   in l.lower()]
        warnings = [l for l in r.stderr.split('\n') if 'warning:' in l.lower()]
        return {'ok': r.returncode == 0,
                'errors': errors[:10], 'warnings': warnings[:10],
                'compiler': gpp}
    except subprocess.TimeoutExpired:
        return {'ok': False, 'errors': ['Compile check timed out'],
                'warnings': [], 'compiler': gpp}
    except Exception as e:
        return {'ok': None, 'errors': [str(e)],
                'warnings': [], 'compiler': gpp}


def analyse_test_file(test_file: str) -> dict:
    """
    Parse a generated .cpp test file and compute coverage metrics.
    No compiler needed — pure text analysis.
    """
    content = pathlib.Path(test_file).read_text(errors='replace') \
              if pathlib.Path(test_file).exists() else ''

    tests = _UNIT_TEST_RE.findall(content)   # [(suite, name), ...]
    total = len(tests)
    assert_count = len(_ASSERT_RE.findall(content))

    nominal_tests    = sum(1 for _, n in tests if _NOMINAL_RE.search(n))
    boundary_tests   = sum(1 for _, n in tests if _BOUNDARY_RE.search(n))
    fault_tests      = sum(1 for _, n in tests if _FAULT_RE.search(n))
    regression_tests = len(_REGRESSION_RE.findall(content))

    # Group by suite (= function name)
    suites = {}
    for suite, name in tests:
        suites.setdefault(suite, []).append(name)

    # Per-function coverage diagnosis
    coverage_gaps = []
    for suite, names in suites.items():
        has_nominal  = any(_NOMINAL_RE.search(n)  for n in names)
        has_boundary = any(_BOUNDARY_RE.search(n) for n in names)
        has_fault    = any(_FAULT_RE.search(n)    for n in names)
        if not has_boundary:
            coverage_gaps.append({'fn': suite, 'missing': 'BVA / boundary test'})
        if not has_fault:
            coverage_gaps.append({'fn': suite, 'missing': 'Fault / negative test'})

    # Estimated branch coverage (heuristic):
    # 1 nominal = ~50% branch, +boundary = +20%, +fault = +15%
    estimated_branch = 0.0
    if total > 0:
        cov  = 50.0 * (nominal_tests / total)
        cov += 20.0 * (boundary_tests / total)
        cov += 15.0 * (fault_tests / total)
        estimated_branch = min(85.0, cov)

    # Test type distribution (for pyramid)
    # All tests in generated/ are component (unit) level
    pyramid = {
        'unit':        total,
        'integration': 0,   # populated from ftests/
        'system':      0,
        'acceptance':  0,
    }
    # Scan ftests/ if present
    ftests_dir = pathlib.Path('ftests')
    if ftests_dir.exists():
        for f in ftests_dir.glob('*.cpp'):
            t = f.read_text(errors='replace')
            pyramid['integration'] += len(_UNIT_TEST_RE.findall(t))
        for f in ftests_dir.glob('*.feature'):
            # Count Gherkin Scenarios
            pyramid['acceptance'] += t.count('Scenario:') + t.count('Scenario Outline:')

    return {
        'test_file':         test_file,
        'total_tests':       total,
        'assert_count':      assert_count,
        'asserts_per_test':  round(assert_count / total, 1) if total else 0,
        'suite_count':       len(suites),
        'nominal_tests':     nominal_tests,
        'boundary_tests':    boundary_tests,
        'fault_tests':       fault_tests,
        'regression_tests':  regression_tests,
        'estimated_branch_coverage': round(estimated_branch, 1),
        'coverage_gaps':     coverage_gaps[:20],
        'pyramid':           pyramid,
        'suites':            {k: len(v) for k, v in suites.items()},
    }


def run_all(generated_dir: str = 'generated',
            include_dirs: list = None) -> dict:
    """
    Run compile check + coverage analysis on all generated test files.
    Writes results to generated/runner_report.json.
    Returns aggregated metrics dict.
    """
    gen_dir = pathlib.Path(generated_dir)
    test_files = list(gen_dir.glob('*_generated_tests.cpp'))

    if not test_files:
        return {'files': 0, 'total_tests': 0, 'compile_ok': None}

    aggregated = {
        'timestamp':    time.strftime('%Y-%m-%d %H:%M:%S'),
        'files':        len(test_files),
        'total_tests':  0,
        'assert_count': 0,
        'boundary_tests': 0,
        'fault_tests':  0,
        'estimated_branch_coverage': 0.0,
        'compile_results': [],
        'coverage_gaps': [],
        'pyramid': {'unit':0,'integration':0,'system':0,'acceptance':0},
        'per_file': [],
    }

    for tf in test_files:
        cmp = compile_check(str(tf), include_dirs)
        cov = analyse_test_file(str(tf))

        aggregated['total_tests']   += cov['total_tests']
        aggregated['assert_count']  += cov['assert_count']
        aggregated['boundary_tests']+= cov['boundary_tests']
        aggregated['fault_tests']   += cov['fault_tests']
        aggregated['coverage_gaps'] += cov['coverage_gaps']
        for k in aggregated['pyramid']:
            aggregated['pyramid'][k] += cov['pyramid'].get(k, 0)

        aggregated['compile_results'].append({
            'file':     tf.name,
            'ok':       cmp['ok'],
            'errors':   cmp['errors'],
        })
        aggregated['per_file'].append({**cov, 'compile': cmp})

    # Average branch coverage
    if aggregated['files'] > 0:
        aggregated['estimated_branch_coverage'] = round(
            sum(f['estimated_branch_coverage'] for f in aggregated['per_file'])
            / aggregated['files'], 1
        )

    compile_oks = [c['ok'] for c in aggregated['compile_results'] if c['ok'] is not None]
    aggregated['compile_pass_rate'] = (
        round(sum(compile_oks) / len(compile_oks) * 100, 1)
        if compile_oks else None
    )

    # Write report
    out = gen_dir / 'runner_report.json'
    out.write_text(json.dumps(aggregated, indent=2), encoding='utf-8')
    return aggregated


# ─── Standalone test ───────────────────────────────────────────────────────────

if __name__ == '__main__':
    import sys
    if len(sys.argv) > 1:
        result = analyse_test_file(sys.argv[1])
        print(json.dumps(result, indent=2))
    else:
        result = run_all()
        print(f"Files: {result['files']}")
        print(f"Total tests: {result['total_tests']}")
        print(f"Estimated branch coverage: {result['estimated_branch_coverage']}%")
        print(f"Coverage gaps: {len(result['coverage_gaps'])}")
