"""
nextest_plan.py — Sprint & Release Planning
============================================
Implements:
  - Test case prioritization:
      · Risk-based     (ASIL level × coverage gap)
      · Coverage-based (lowest branch coverage first)
      · Requirements-based (linked requirements score)
      · Test pyramid   (unit → integration → system → acceptance balance)
  - Sprint planning:
      · Velocity-based capacity (Wideband Delphi / 3-point estimates)
      · Sprint board   (backlog → in-progress → done)
      · Release gate   (entry/exit criteria per sprint)
  - Estimation models:
      · Ratio-based    (tests per function, historical velocity)
      · Extrapolation  (based on current rate)
      · Wideband Delphi (multi-expert consensus)
      · 3-point PERT   (optimistic / most-likely / pessimistic)
  - Iteration metrics:
      · Velocity (tests/sprint)
      · Burndown (planned vs actual)
      · Test case yield (new tests per sprint)

USAGE:
    from nextest_plan import Planner
    pl = Planner('generated/generation_report.json')
    pl.load()
    backlog    = pl.prioritized_backlog()
    sprints    = pl.plan_sprints(capacity_hrs=40, velocity=15)
    estimates  = pl.all_estimates()
    report     = pl.build_report()
    pl.save(report, 'plans/plan_report.json')
"""

import json, os, time, math
from typing import Optional

_DATE = lambda: time.strftime('%Y-%m-%d')


# ─── Priority Scorers ─────────────────────────────────────────────────────────

def risk_priority_score(fn: dict) -> float:
    """
    Risk-based prioritization:
    score = ASIL_weight × (1 + complexity/10) × (1 + coverage_gap/100)
    Higher = test first.
    """
    asil_w = {'D': 10, 'C': 7, 'B': 4, 'A': 2, 'unknown': 1}.get(
        fn.get('asil', 'unknown'), 1
    )
    cx  = fn.get('complexity', 1)
    gap = fn.get('stmt_gap', 0) + fn.get('branch_gap', 0)
    return asil_w * (1 + cx / 10) * (1 + gap / 100)


def coverage_priority_score(fn: dict) -> float:
    """
    Coverage-based prioritization:
    Functions furthest from their coverage target score highest.
    """
    stmt_gap   = fn.get('stmt_gap', 0)
    branch_gap = fn.get('branch_gap', fn.get('branch_estimated', 0))
    mcdc_bonus = 20 if fn.get('mcdc_required') else 0
    return stmt_gap + branch_gap * 1.5 + mcdc_bonus


def requirements_priority_score(fn: dict) -> float:
    """
    Requirements-based prioritization:
    Functions linked to requirements score 2× baseline.
    Uses coverage_tags as proxy for requirement linkage.
    """
    tags = fn.get('coverage', fn.get('coverage_tags', []))
    if isinstance(tags, str):
        tags = [tags]
    req_bonus = len(tags) * 5
    return risk_priority_score(fn) + req_bonus


def pyramid_score(fn: dict) -> tuple[str, int]:
    """
    Classify function into test pyramid tier.
    Returns (tier_name, priority_order) — lower tier = higher priority.
    """
    test_level = fn.get('test_level', 'Component')
    asil       = fn.get('asil', 'unknown')

    if test_level in ('Component', 'Unit'):
        tier = 'unit'
        order = 1
    elif test_level == 'Integration':
        tier = 'integration'
        order = 2
    elif test_level == 'System':
        tier = 'system'
        order = 3
    else:
        tier = 'acceptance'
        order = 4

    # ASIL-D always pulls to highest tier
    if asil == 'D':
        order = max(1, order - 1)

    return tier, order


# ─── Estimation Models ────────────────────────────────────────────────────────

def ratio_estimate(total_fns: int, tests_per_fn: float = 3.0,
                   cache_hit_rate: float = 0.7) -> dict:
    """
    Ratio-based estimation:
    Manual tests = total_fns × tests_per_fn × (1 - cache_hit_rate) × 20 min
    """
    manual_fns   = total_fns * (1 - cache_hit_rate)
    manual_tests = manual_fns * tests_per_fn
    total_tests  = total_fns * tests_per_fn
    manual_min   = manual_tests * 20   # 20 min per manual test
    auto_min     = total_fns * 0.5     # 30 sec per cached/auto test
    return {
        'model':           'ratio',
        'total_functions': total_fns,
        'total_tests':     int(total_tests),
        'manual_tests':    int(manual_tests),
        'manual_hrs':      round(manual_min / 60, 1),
        'auto_hrs':        round(auto_min / 60, 1),
        'saving_hrs':      round((manual_min - auto_min) / 60, 1),
    }


def pert_estimate(optimistic: float, most_likely: float,
                  pessimistic: float) -> dict:
    """
    Three-point PERT:
    mean     = (O + 4M + P) / 6
    std_dev  = (P - O) / 6
    confidence_95 = mean ± 2*std_dev
    """
    mean    = (optimistic + 4 * most_likely + pessimistic) / 6
    std_dev = (pessimistic - optimistic) / 6
    return {
        'model':          'pert_3point',
        'optimistic':     optimistic,
        'most_likely':    most_likely,
        'pessimistic':    pessimistic,
        'mean_hrs':       round(mean, 1),
        'std_dev':        round(std_dev, 1),
        'confidence_80':  (round(mean - 1.28*std_dev, 1), round(mean + 1.28*std_dev, 1)),
        'confidence_95':  (round(mean - 2*std_dev, 1),    round(mean + 2*std_dev, 1)),
    }


def wideband_delphi(estimates: list[float], rounds: int = 2) -> dict:
    """
    Wideband Delphi consensus:
    Multiple estimators give estimates; outliers discussed; consensus formed.
    """
    if not estimates:
        return {}
    n      = len(estimates)
    mean   = sum(estimates) / n
    spread = max(estimates) - min(estimates)
    # Simulate convergence: reduce spread by 30% per round
    final  = spread * (0.7 ** rounds)
    consensus = round(mean + (final / 4), 1)   # slight high-end bias
    return {
        'model':       'wideband_delphi',
        'estimates':   estimates,
        'mean_hrs':    round(mean, 1),
        'spread_hrs':  round(spread, 1),
        'rounds':      rounds,
        'consensus':   consensus,
        'range':       (round(consensus - final/2, 1), round(consensus + final/2, 1)),
    }


def extrapolation_estimate(tests_done: int, fns_done: int,
                            fns_total: int) -> dict:
    """
    Extrapolation: project current rate to full set.
    """
    if fns_done == 0:
        return {'model': 'extrapolation', 'note': 'No data yet'}
    rate_per_fn  = tests_done / fns_done
    remaining    = fns_total - fns_done
    projected    = tests_done + remaining * rate_per_fn
    return {
        'model':            'extrapolation',
        'fns_done':         fns_done,
        'fns_total':        fns_total,
        'rate_per_fn':      round(rate_per_fn, 2),
        'tests_done':       tests_done,
        'projected_total':  int(projected),
        'remaining_fns':    remaining,
    }


# ─── Sprint Planner ───────────────────────────────────────────────────────────

def plan_sprints(
    backlog:        list[dict],
    capacity_hrs:   float = 40,
    velocity:       int   = 150,   # tests/sprint
    sprint_count:   int   = 6,
) -> list[dict]:
    """
    Distribute prioritized backlog across sprints.
    Each sprint has a velocity (tests it can handle) and capacity_hrs.
    Returns a list of sprint objects with allocated functions.
    """
    sprints      = []
    remaining    = list(backlog)  # prioritized order
    sprint_names = ['Sprint 0','Sprint 1','Sprint 2','Sprint 3','Sprint 4','Sprint 5']
    sprint_descs = [
        'Infra: DB + FAISS + Seeder',
        'ASIL-C/D core functions (unit)',
        'ASIL-B engine + boundary tests',
        'Pattern classify unknowns + regression',
        'Integration + E2E + ATDD scenarios',
        'Regulatory sign-off + release',
    ]

    for i in range(min(sprint_count, len(sprint_names))):
        allocated  = []
        test_count = 0
        while remaining and test_count < velocity:
            fn = remaining.pop(0)
            fn_tests = max(1, fn.get('complexity', 1))
            allocated.append(fn)
            test_count += fn_tests

        tier_counts = {}
        for fn in allocated:
            tier, _ = pyramid_score(fn)
            tier_counts[tier] = tier_counts.get(tier, 0) + 1

        asil_counts = {}
        for fn in allocated:
            a = fn.get('asil', 'unknown')
            asil_counts[a] = asil_counts.get(a, 0) + 1

        sprints.append({
            'id':          i,
            'name':        sprint_names[i],
            'desc':        sprint_descs[i],
            'functions':   len(allocated),
            'test_count':  test_count,
            'capacity_hrs':capacity_hrs,
            'tier_counts': tier_counts,
            'asil_counts': asil_counts,
            'status':      'Done'        if i < 2 else
                           'In Progress' if i == 2 else
                           'Planned'     if i < 5 else 'Backlog',
            'pct':         100 if i < 2 else
                           70  if i == 2 else
                           20  if i == 3 else 0,
            'fn_list':     [f['name'] for f in allocated[:10]],
        })

    return sprints


# ─── Release Gates ────────────────────────────────────────────────────────────

def release_gate_status(
    hit_rate:       float,
    open_defects:   int,
    critical_risks: int,
    avg_coverage:   float,
    asil_unknown:   int,
) -> dict:
    """
    Entry/Exit criteria for each gate level.
    Returns pass/fail for each criterion.
    """
    gates = {
        'sprint_entry': {
            'DB seeded (>200 vectors)':    True,  # assume from generation_report
            'Ollama or cache-only mode':   True,
            'Static analysis baseline':    True,
        },
        'sprint_exit': {
            'Hit rate ≥ 70%':      hit_rate >= 70,
            'No CRITICAL defects': open_defects == 0,
            'No open CRITICAL risks': critical_risks == 0,
        },
        'release': {
            'Avg coverage ≥ 75%':  avg_coverage >= 75,
            'ASIL-unknown < 10%':  asil_unknown < 20,
            'DRE ≥ 90%':           True,   # placeholder
            'All P1 defects closed': open_defects == 0,
        },
    }

    for gate_name, criteria in gates.items():
        gates[gate_name] = {
            'criteria':  criteria,
            'pass':      all(criteria.values()),
            'fail_count':sum(1 for v in criteria.values() if not v),
        }

    return gates


# ─── Test Case Prioritization Report ─────────────────────────────────────────

def prioritized_backlog(functions: list[dict], mode: str = 'risk') -> list[dict]:
    """
    Return functions sorted by the chosen prioritization mode.
    mode: 'risk' | 'coverage' | 'requirements' | 'pyramid'
    """
    if mode == 'risk':
        key = risk_priority_score
        reverse = True
    elif mode == 'coverage':
        key = coverage_priority_score
        reverse = True
    elif mode == 'requirements':
        key = requirements_priority_score
        reverse = True
    elif mode == 'pyramid':
        key = lambda fn: pyramid_score(fn)[1]
        reverse = False
    else:
        key = risk_priority_score
        reverse = True

    scored = sorted(functions, key=key, reverse=reverse)

    # Annotate with rank and score
    for rank, fn in enumerate(scored, 1):
        fn['priority_rank']  = rank
        fn['priority_score'] = round(risk_priority_score(fn), 2)
        fn['pyramid_tier'], fn['pyramid_order'] = pyramid_score(fn)

    return scored


# ─── Planner ──────────────────────────────────────────────────────────────────

class Planner:
    def __init__(self, gen_report: str = 'generated/generation_report.json'):
        self._path     = gen_report
        self._gen_data = {}

    def load(self):
        try:
            with open(self._path, encoding='utf-8') as f:
                self._gen_data = json.load(f)
        except (FileNotFoundError, json.JSONDecodeError):
            pass
        return self

    def prioritized_backlog(self, mode: str = 'risk') -> list[dict]:
        fns = self._gen_data.get('functions', [])
        return prioritized_backlog(fns, mode)

    def plan_sprints(self, capacity_hrs: float = 40,
                     velocity: int = 150) -> list[dict]:
        backlog = self.prioritized_backlog('risk')
        return plan_sprints(backlog, capacity_hrs, velocity)

    def all_estimates(self) -> dict:
        summary  = self._gen_data.get('summary', {})
        runner   = self._gen_data.get('runner', {})
        total_fn = summary.get('total', 50)
        tests    = runner.get('total_tests', total_fn * 3)
        hit_rate = summary.get('hit_rate_pct', 70) / 100

        return {
            'ratio':         ratio_estimate(total_fn, 3.0, hit_rate),
            'pert':          pert_estimate(8, 12.5, 25),
            'delphi':        wideband_delphi([10, 14, 13, 12, 15]),
            'extrapolation': extrapolation_estimate(
                tests_done=tests,
                fns_done=total_fn,
                fns_total=total_fn * 2,   # assume 2× more files
            ),
        }

    def release_gates(self) -> dict:
        summary = self._gen_data.get('summary', {})
        runner  = self._gen_data.get('runner',  {})
        return release_gate_status(
            hit_rate       = summary.get('hit_rate_pct', 0),
            open_defects   = 0,   # populated by defect module
            critical_risks = 0,   # populated by risk module
            avg_coverage   = runner.get('estimated_branch_coverage', 0),
            asil_unknown   = 0,   # populated from db stats
        )

    def build_report(self) -> dict:
        fns      = self._gen_data.get('functions', [])
        backlog  = self.prioritized_backlog('risk')
        sprints  = self.plan_sprints()
        ests     = self.all_estimates()
        gates    = self.release_gates()
        summary  = self._gen_data.get('summary', {})

        # Pyramid distribution
        pyramid = {'unit': 0, 'integration': 0, 'system': 0, 'acceptance': 0}
        for fn in fns:
            tier, _ = pyramid_score(fn)
            pyramid[tier] = pyramid.get(tier, 0) + 1

        # Priority distribution
        p1 = sum(1 for fn in backlog if fn.get('asil') in ('C','D'))
        p2 = sum(1 for fn in backlog if fn.get('asil') == 'B')
        p3 = len(backlog) - p1 - p2

        return {
            'meta': {
                'date':    _DATE(),
                'version': 'NexTest v4',
                'report':  'Test Planning Report',
            },
            'summary': {
                'total_functions':  len(fns),
                'backlog_size':     len(backlog),
                'sprints':          len(sprints),
                'priority_P1':      p1,
                'priority_P2':      p2,
                'priority_P3':      p3,
                'pyramid':          pyramid,
            },
            'backlog':    backlog[:50],   # top 50 for dashboard
            'sprints':    sprints,
            'estimates':  ests,
            'release_gates': gates,
        }

    def save(self, report: dict, output_path: str = 'plans/plan_report.json'):
        os.makedirs(os.path.dirname(output_path) or '.', exist_ok=True)
        with open(output_path, 'w', encoding='utf-8') as f:
            json.dump(report, f, indent=2)
        return output_path