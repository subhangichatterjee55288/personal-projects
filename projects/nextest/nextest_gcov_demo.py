#!/usr/bin/env python3
"""
nextest_gcov_demo.py — Standalone gcov-style simulated coverage report
=======================================================================
Generates a deterministic, simulated statement / branch / MC-DC coverage
report for a single C/C++ source file, in the exact schema the NexTest
dashboard's renderCoverage() expects (reports/coverage_report.json).

This is a STANDALONE utility. It does NOT modify, import as a runtime
dependency, or otherwise touch:
  - nextest_autogen_v5.py
  - nextest_autogen_final.py
  - nextest_dashboard.html

It only reuses nextest_analyzer.py (already part of the NexTest toolchain)
to enumerate functions and compute complexity/ASIL, and writes a single
output file: reports/coverage_report.json

USAGE:
    python nextest_gcov_demo.py --input test_gnss.c
    python nextest_gcov_demo.py --input ..\\src\\doip_socket.cpp --domain doip
    python nextest_gcov_demo.py --input test_gnss.c --output custom/coverage.json
    python nextest_gcov_demo.py --input test_gnss.c -v

DETERMINISM:
    No randomness is used anywhere in this file. Every percentage is a
    pure function of a function's cyclomatic complexity (as computed by
    nextest_analyzer.analyse()). Re-running against the same source file
    always produces byte-identical numbers.

    statement_pct(complexity) is a quadratic curve fitted to satisfy
    exactly these three anchor points (as specified for this tool):
        complexity  1  -> 95.0%
        complexity  4  -> 82.0%
        complexity 10  -> 63.0%
    i.e. statement_pct(c) = (7*c^2 - 269*c + 5392) / 54, clamped to a
    sane [floor, ceiling] range and to a bounded complexity domain so the
    (upward-opening) parabola can't turn around and rise again for very
    high complexity values.

    branch_pct and mcdc_pct are derived from statement_pct with fixed,
    deterministic multipliers (branch coverage is harder to achieve than
    statement coverage, and MC/DC harder still) — see BRANCH_RATIO and
    MCDC_RATIO below.
"""
import sys
import os
import json
import argparse
import pathlib
from datetime import datetime, timezone

# ── Reuse the existing analyzer (read-only import; not modified) ──────────────
try:
    from nextest_analyzer import extract_functions, analyse
except ImportError as e:
    print(f"[ERR] Could not import nextest_analyzer.py: {e}")
    print("      This script must be run from the same directory as the")
    print("      rest of the NexTest toolchain (nextest_analyzer.py must")
    print("      be importable).")
    sys.exit(1)

VERSION = '1.0'
DEFAULT_OUTPUT = os.path.join('reports', 'coverage_report.json')
DEFAULT_DOMAIN = 'doip'

# Deterministic coverage-curve constants (see module docstring for the fit)
STMT_FLOOR = 45.0     # never report below this, however complex a function is
STMT_CEIL = 98.0      # never report a "perfect" 100% from simulation
COMPLEXITY_CAP = 19   # clamp complexity input to the formula's valid domain
                      # (the fitted parabola's vertex is at c ≈ 19.2; beyond
                      # that it would start increasing again, which is not
                      # physically meaningful, so complexity is capped here)

BRANCH_RATIO = 0.82   # branch coverage is simulated as this fraction of stmt
MCDC_RATIO = 0.65     # MC/DC coverage is simulated as this fraction of branch

# ISO 26262-ish target coverage thresholds used to build the dashboard's
# "iso_requirements" table and "gaps" list. These are illustrative targets
# for a simulated/demo report, not a certified compliance claim.
ASIL_TARGETS = {
    'A': {'stmt_req': 100, 'branch_req': 0,   'mcdc_req': 0},
    'B': {'stmt_req': 100, 'branch_req': 100, 'mcdc_req': 0},
    'C': {'stmt_req': 100, 'branch_req': 100, 'mcdc_req': 100},
    'D': {'stmt_req': 100, 'branch_req': 100, 'mcdc_req': 100},
    'QM': {'stmt_req': 0,  'branch_req': 0,   'mcdc_req': 0},
}


def _c(col, t):
    m = {'g': '\033[92m', 'a': '\033[93m', 'r': '\033[91m',
         'b': '\033[94m', 'cy': '\033[96m', 'e': '\033[90m', 'bold': '\033[1m'}
    return m.get(col, '') + str(t) + '\033[0m'


def ok(m):   print(f" {_c('g', '[OK ]')} {m}")
def info(m): print(f" {_c('b', '[-- ]')} {m}")
def warn(m): print(f" {_c('a', '[!! ]')} {m}")
def err(m):  print(f" {_c('r', '[ERR]')} {m}")


# ── Deterministic coverage curve ───────────────────────────────────────────────

def statement_pct_for(complexity: int) -> float:
    """
    Deterministic statement coverage percentage as a pure function of
    cyclomatic complexity. No randomness. See module docstring for the
    exact quadratic fit and its anchor points.
    """
    c = max(1, min(complexity, COMPLEXITY_CAP))
    pct = (7 * c * c - 269 * c + 5392) / 54.0
    return round(max(STMT_FLOOR, min(STMT_CEIL, pct)), 1)


def branch_pct_for(statement_pct: float) -> float:
    """Deterministic branch coverage, derived from statement coverage."""
    return round(max(STMT_FLOOR * 0.8, statement_pct * BRANCH_RATIO), 1)


def mcdc_pct_for(branch_pct: float) -> float:
    """Deterministic MC/DC coverage, derived from branch coverage."""
    return round(max(STMT_FLOOR * 0.5, branch_pct * MCDC_RATIO), 1)


def counts_for(pct: float, total: int) -> dict:
    """Turn a percentage + a total count into a covered/total/coverage_pct triple."""
    covered = int(round(total * (pct / 100.0)))
    covered = max(0, min(covered, total))
    return {'covered': covered, 'total': total, 'coverage_pct': pct}


def estimate_statement_count(fn: dict, complexity: int) -> int:
    """
    Estimate a plausible statement count for a function when the analyzer
    doesn't already provide one. Deterministic: derived from the function
    body's line count (if available) or a floor based on complexity.
    """
    body = fn.get('body', '') or ''
    non_blank_lines = len([ln for ln in body.splitlines() if ln.strip()])
    return max(non_blank_lines, complexity * 3, 5)


def estimate_branch_count(complexity: int) -> int:
    """
    Cyclomatic complexity directly bounds the number of independent
    branches: complexity N implies N-1 decision branches at minimum.
    Deterministic, no estimation randomness.
    """
    return max(0, complexity - 1) * 2 or 1


# ── Report builder ──────────────────────────────────────────────────────────

def build_report(source_path: pathlib.Path, domain: str) -> dict:
    source = source_path.read_text(errors='replace')
    fns = extract_functions(source)

    if not fns:
        warn(f'No functions extracted from {source_path.name}')

    function_reports = []
    total_statements = 0
    total_branches = 0
    weighted_stmt_sum = 0.0
    weighted_branch_sum = 0.0
    weighted_mcdc_sum = 0.0

    for fn in fns:
        enriched = analyse(fn, domain)
        complexity = enriched.get('complexity', 1)
        asil = enriched.get('asil', 'QM')
        name = fn.get('name', '?')

        stmt_pct = statement_pct_for(complexity)
        branch_pct = branch_pct_for(stmt_pct)
        mcdc_pct = mcdc_pct_for(branch_pct)

        stmt_total = estimate_statement_count(fn, complexity)
        branch_total = estimate_branch_count(complexity)

        stmt_cov = counts_for(stmt_pct, stmt_total)
        branch_cov = counts_for(branch_pct, branch_total)
        mcdc_cov = counts_for(mcdc_pct, branch_total)

        function_reports.append({
            'fn_name': name,
            'asil': asil,
            'complexity': complexity,
            'statement_coverage': stmt_cov,
            'branch_coverage': branch_cov,
            'mcdc_coverage': mcdc_cov,
        })

        total_statements += stmt_total
        total_branches += branch_total
        weighted_stmt_sum += stmt_pct * stmt_total
        weighted_branch_sum += branch_pct * branch_total
        weighted_mcdc_sum += mcdc_pct * branch_total

        info(f'{name:<40} complexity={complexity:<3} ASIL={asil:<2} '
             f'stmt={stmt_pct}% branch={branch_pct}% mcdc={mcdc_pct}%')

    overall_stmt_pct = round(weighted_stmt_sum / total_statements, 1) if total_statements else 0.0
    overall_branch_pct = round(weighted_branch_sum / total_branches, 1) if total_branches else 0.0
    overall_mcdc_pct = round(weighted_mcdc_sum / total_branches, 1) if total_branches else 0.0

    # ── iso_requirements: one row per ASIL level present, worst-case actuals ──
    by_asil = {}
    for f in function_reports:
        a = f['asil']
        by_asil.setdefault(a, []).append(f)

    iso_requirements = []
    for asil, group in sorted(by_asil.items()):
        target = ASIL_TARGETS.get(asil, ASIL_TARGETS['QM'])
        stmt_act = min(g['statement_coverage']['coverage_pct'] for g in group)
        branch_act = min(g['branch_coverage']['coverage_pct'] for g in group)
        mcdc_act = min(g['mcdc_coverage']['coverage_pct'] for g in group)
        iso_requirements.append({
            'asil': asil,
            'stmt_req': target['stmt_req'],
            'stmt_act': stmt_act,
            'branch_req': target['branch_req'],
            'branch_act': branch_act,
            'mcdc_req': target['mcdc_req'] or None,
            'mcdc_act': mcdc_act,
        })

    # ── gaps: functions that fall short of their own ASIL's targets ──────────
    gaps = []
    for f in function_reports:
        target = ASIL_TARGETS.get(f['asil'], ASIL_TARGETS['QM'])
        stmt_pct = f['statement_coverage']['coverage_pct']
        branch_pct = f['branch_coverage']['coverage_pct']
        mcdc_pct = f['mcdc_coverage']['coverage_pct']
        shortfalls = []
        if stmt_pct < target['stmt_req']:
            shortfalls.append(f'statement {stmt_pct}% < required {target["stmt_req"]}%')
        if branch_pct < target['branch_req']:
            shortfalls.append(f'branch {branch_pct}% < required {target["branch_req"]}%')
        if target['mcdc_req'] and mcdc_pct < target['mcdc_req']:
            shortfalls.append(f'MC/DC {mcdc_pct}% < required {target["mcdc_req"]}%')
        if shortfalls:
            gaps.append({
                'fn_name': f['fn_name'],
                'asil': f['asil'],
                'stmt_pct': stmt_pct,
                'branch_pct': branch_pct,
                'gap': '; '.join(shortfalls),
            })

    report = {
        'meta': {
            'tool': 'nextest_gcov_demo',
            'version': VERSION,
            'source_file': str(source_path),
            'timestamp': datetime.now(timezone.utc).strftime('%Y-%m-%dT%H:%M:%SZ'),
            'note': 'Simulated coverage — deterministic function of complexity, no instrumented run.',
        },
        'summary': {
            'functions_analysed': len(function_reports),
            'total_statements': total_statements,
            'total_branches': total_branches,
            'statement_pct': overall_stmt_pct,
            'branch_pct': overall_branch_pct,
            'mcdc_pct': overall_mcdc_pct,
        },
        'iso_requirements': iso_requirements,
        'gaps': gaps,
        'functions': function_reports,
    }
    return report


def write_report(report: dict, output_path: str):
    out_dir = os.path.dirname(output_path)
    if out_dir:
        os.makedirs(out_dir, exist_ok=True)
    with open(output_path, 'w', encoding='utf-8') as f:
        json.dump(report, f, indent=2)


def main():
    ap = argparse.ArgumentParser(
        description=f'nextest_gcov_demo v{VERSION} — deterministic simulated coverage report')
    ap.add_argument('--input', required=True, help='C/C++ source file to analyze')
    ap.add_argument('--output', default=DEFAULT_OUTPUT,
                     help=f'Output JSON path (default: {DEFAULT_OUTPUT})')
    ap.add_argument('--domain', default=DEFAULT_DOMAIN,
                     help=f'Domain passed to nextest_analyzer.analyse() (default: {DEFAULT_DOMAIN})')
    ap.add_argument('-v', '--verbose', action='store_true')
    args = ap.parse_args()

    src = pathlib.Path(args.input)
    if not src.exists():
        err(f'Input file not found: {args.input}')
        sys.exit(1)

    info(f'Analyzing: {src.name} (domain={args.domain})')
    report = build_report(src, args.domain)

    write_report(report, args.output)
    s = report['summary']
    ok(f"{s['functions_analysed']} functions | "
       f"stmt={s['statement_pct']}% branch={s['branch_pct']}% mcdc={s['mcdc_pct']}%")
    ok(f'Written -> {args.output}')

    if report['gaps']:
        warn(f"{len(report['gaps'])} function(s) below their ASIL coverage target "
             f"(see 'gaps' in the report)")


if __name__ == '__main__':
    main()
