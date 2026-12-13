"""
nextest_monitor.py — Test Monitoring & Control (ISO/IEC/IEEE 29119-3)
======================================================================
Aggregates all NexTest modules into the 7 metric categories required
by ISO/IEC/IEEE 29119-3 for Test Progress Reports and Completion Reports:

  1. Project progress metrics
  2. Test progress metrics
  3. Product quality metrics
  4. Defect metrics
  5. Risk metrics
  6. Coverage metrics
  7. Cost/effort metrics

Also produces:
  - Test Progress Report  (29119-3 §9.2)
  - Test Completion Report (29119-3 §9.3)

Reads from:
  - generated/generation_report.json
  - generated/techniques_report.json
  - coverage/coverage_report.json
  - db/nextest_feedback.db  (defects + risks + regression + feedback)

USAGE:
    from nextest_monitor import Monitor
    m = Monitor()
    m.load_all()
    report = m.build_report()
    m.save(report, 'reports/monitor_report.json')
    html   = m.progress_report_html(report)
"""

import json, os, time, sqlite3
from typing import Optional

# ─── Defaults & config ────────────────────────────────────────────────────────

_SPRINT_PLANNED_TESTS = 150   # nominal sprint test target
_SPRINT_CAPACITY_HRS  = 40    # hours per sprint

_DATE  = lambda: time.strftime('%Y-%m-%d')
_TS    = lambda: time.strftime('%Y-%m-%dT%H:%M:%S')


def _safe_pct(num, den):
    return round(num / den * 100, 1) if den else 0.0


# ─── Monitor ──────────────────────────────────────────────────────────────────

class Monitor:
    def __init__(
        self,
        gen_report:       str = 'generated/generation_report.json',
        techniques_report:str = 'generated/techniques_report.json',
        coverage_report:  str = 'coverage/coverage_report.json',
        db_path:          str = 'db/nextest_feedback.db',
    ):
        self._gen_path  = gen_report
        self._tech_path = techniques_report
        self._cov_path  = coverage_report
        self._db_path   = db_path

        self._gen_data  = {}
        self._tech_data = {}
        self._cov_data  = {}
        self._db_conn:  Optional[sqlite3.Connection] = None

    # ── Loaders ───────────────────────────────────────────────────────────────

    def load_all(self):
        self._load_json(self._gen_path,  '_gen_data')
        self._load_json(self._tech_path, '_tech_data')
        self._load_json(self._cov_path,  '_cov_data')
        self._connect_db()
        return self

    def _load_json(self, path: str, attr: str):
        try:
            with open(path, encoding='utf-8') as f:
                setattr(self, attr, json.load(f))
        except (FileNotFoundError, json.JSONDecodeError):
            pass

    def _connect_db(self):
        if os.path.exists(self._db_path):
            try:
                self._db_conn = sqlite3.connect(self._db_path)
                self._db_conn.row_factory = sqlite3.Row
            except Exception:
                pass

    # ── Section builders ──────────────────────────────────────────────────────

    def _project_progress(self) -> dict:
        """
        1. Project progress metrics:
           - Sprints planned vs completed
           - Story points planned vs delivered
           - Schedule variance
        """
        sprints = self._gen_data.get('sprints', [])
        total      = len(sprints)
        done       = sum(1 for s in sprints if s.get('status') == 'Done')
        in_prog    = sum(1 for s in sprints if s.get('status') == 'In Progress')
        planned    = sum(1 for s in sprints if s.get('status') == 'Planned')
        backlog    = sum(1 for s in sprints if s.get('status') == 'Backlog')
        overall_pct= round(sum(s.get('pct',0) for s in sprints) / max(total,1), 1)

        return {
            'total_sprints':    total,
            'done':             done,
            'in_progress':      in_prog,
            'planned':          planned,
            'backlog':          backlog,
            'overall_pct':      overall_pct,
            'schedule_status':  'ON_TRACK' if overall_pct >= (done/max(total,1)*100 - 10)
                                else 'AT_RISK',
            'sprints':          sprints,
        }

    def _test_progress(self) -> dict:
        """
        2. Test progress metrics:
           - Tests planned vs generated
           - Hit rate (cache performance)
           - LLM generation counts
           - Regression candidate count
        """
        summary  = self._gen_data.get('summary', {})
        runner   = self._gen_data.get('runner',  {})
        total_fn = summary.get('total', 0)
        exact    = summary.get('exact',   0)
        pattern  = summary.get('pattern', 0)
        llm      = (summary.get('llm_fast', 0) +
                    summary.get('llm_primary', 0) +
                    summary.get('llm_deep', 0))
        failed   = summary.get('failed', 0)
        hit_rate = _safe_pct(exact + pattern, total_fn)

        tests_generated = runner.get('total_tests', 0)
        boundary        = runner.get('boundary_tests', 0)
        fault           = runner.get('fault_tests', 0)
        nominal         = max(0, tests_generated - boundary - fault)

        # Regression from DB
        reg_open = 0
        if self._db_conn:
            try:
                row = self._db_conn.execute(
                    "SELECT COUNT(*) FROM regression_candidates WHERE status='OPEN'"
                ).fetchone()
                reg_open = row[0] if row else 0
            except Exception:
                pass

        planned_target = max(total_fn * 3, _SPRINT_PLANNED_TESTS)  # 3 tests/fn minimum
        completion_pct = _safe_pct(tests_generated, planned_target)

        return {
            'functions_processed':  total_fn,
            'cache_exact':          exact,
            'cache_pattern':        pattern,
            'llm_generated':        llm,
            'failed':               failed,
            'hit_rate_pct':         hit_rate,
            'tests_generated':      tests_generated,
            'nominal_tests':        nominal,
            'boundary_tests':       boundary,
            'fault_tests':          fault,
            'planned_target':       int(planned_target),
            'completion_pct':       completion_pct,
            'regression_open':      reg_open,
            'status':               'PASS' if hit_rate >= 70 and failed == 0 else
                                    'WARN' if hit_rate >= 40 else 'FAIL',
        }

    def _product_quality(self) -> dict:
        """
        3. Product quality metrics:
           - Static analysis quality score
           - AUTOSAR flag count (HIGH/MED/LOW)
           - Halstead effort
           - Complexity distribution
        """
        fns     = self._gen_data.get('functions', [])
        db_data = self._gen_data.get('db', {})

        # Complexity distribution
        cx_dist = {'1-3': 0, '4-7': 0, '8-14': 0, '15+': 0}
        for fn in fns:
            cx = fn.get('complexity', 1)
            if cx <= 3:   cx_dist['1-3'] += 1
            elif cx <= 7: cx_dist['4-7'] += 1
            elif cx <= 14:cx_dist['8-14'] += 1
            else:         cx_dist['15+'] += 1

        # ASIL distribution
        asil_dist = {}
        for fn in fns:
            a = fn.get('asil', 'unknown')
            asil_dist[a] = asil_dist.get(a, 0) + 1

        # Static flags from function records
        high_flags = sum(1 for fn in fns if 'DYN_MEM' in fn.get('static_flags', [])
                                          or 'RECURSION' in fn.get('static_flags', [])
                                          or 'GOTO' in fn.get('static_flags', []))

        avg_cx  = db_data.get('avg_complexity', 0)
        max_cx  = db_data.get('max_complexity', 0)
        total   = max(len(fns), 1)
        quality = max(0, 100 - high_flags * 5 - max(0, avg_cx - 5) * 3)

        return {
            'total_functions':    len(fns),
            'avg_complexity':     avg_cx,
            'max_complexity':     max_cx,
            'complexity_dist':    cx_dist,
            'asil_distribution':  asil_dist,
            'high_autosar_flags': high_flags,
            'quality_score':      round(quality, 1),
            'asil_unknown_count': asil_dist.get('unknown', 0),
            'quality_status':     'GOOD' if quality >= 70 else
                                  'WARN' if quality >= 50 else 'POOR',
        }

    def _defect_metrics(self) -> dict:
        """
        4. Defect metrics (ISO/IEC/IEEE 29119-3):
           - Total, open, closed defects
           - By severity, priority
           - DRE, MTTR
           - Defect density
        """
        if not self._db_conn:
            return {'available': False, 'note': 'No database connection'}

        try:
            rows = self._db_conn.execute("SELECT * FROM defects").fetchall()
        except Exception:
            return {'available': False, 'note': 'defects table not found'}

        total    = len(rows)
        by_sev   = {}
        by_pri   = {}
        by_stat  = {}
        resolve_days = []

        for r in rows:
            r = dict(r)
            by_sev[r['severity']] = by_sev.get(r['severity'], 0) + 1
            by_pri[r['priority']] = by_pri.get(r['priority'], 0) + 1
            by_stat[r['status']]  = by_stat.get(r['status'],  0) + 1
            if r.get('date_found') and r.get('date_resolved'):
                try:
                    from datetime import date as ddate
                    d0 = ddate.fromisoformat(r['date_found'])
                    d1 = ddate.fromisoformat(r['date_resolved'])
                    resolve_days.append((d1 - d0).days)
                except Exception:
                    pass

        closed = by_stat.get('CLOSED', 0) + by_stat.get('RESOLVED', 0)
        open_  = by_stat.get('OPEN', 0)
        dre    = _safe_pct(closed, closed + open_)
        mttr   = round(sum(resolve_days)/len(resolve_days), 1) if resolve_days else None
        fns    = max(self._gen_data.get('summary', {}).get('total', 1), 1)

        return {
            'available':                True,
            'total':                    total,
            'open':                     open_,
            'closed':                   closed,
            'by_severity':              by_sev,
            'by_priority':              by_pri,
            'by_status':                by_stat,
            'defect_removal_efficiency':dre,
            'mean_time_to_resolve_days':mttr,
            'defect_density':           round(total / fns, 3),
            'critical_open':            by_sev.get('CRITICAL', 0)
                                        if by_stat.get('OPEN', 0) else 0,
        }

    def _risk_metrics(self) -> dict:
        """
        5. Risk metrics (ISO 31000):
           - Risk register summary
           - Open HIGH/CRITICAL risks
           - Risk heatmap data
        """
        if not self._db_conn:
            return {'available': False}

        try:
            rows = self._db_conn.execute("SELECT * FROM risks").fetchall()
        except Exception:
            return {'available': False, 'note': 'risks table not found'}

        total     = len(rows)
        by_level  = {'LOW': 0, 'MEDIUM': 0, 'HIGH': 0, 'CRITICAL': 0}
        by_cat    = {'project': 0, 'product': 0}
        open_high = 0

        for r in rows:
            r = dict(r)
            by_level[r.get('risk_level', 'LOW')] = by_level.get(r.get('risk_level','LOW'), 0) + 1
            by_cat[r.get('category', 'project')]  = by_cat.get(r.get('category','project'),   0) + 1
            if (r.get('risk_level') in ('HIGH', 'CRITICAL') and
                    r.get('mitigation_status') not in ('MITIGATED','CLOSED','ACCEPTED')):
                open_high += 1

        return {
            'available':          True,
            'total':              total,
            'by_level':           by_level,
            'by_category':        by_cat,
            'open_high_critical': open_high,
            'critical':           by_level.get('CRITICAL', 0),
            'status':             'PASS' if open_high == 0 else
                                  'WARN' if open_high < 3 else 'FAIL',
        }

    def _coverage_metrics(self) -> dict:
        """
        6. Coverage metrics:
           - Statement, branch coverage averages
           - ASIL-level compliance
           - MC/DC required functions
           - Coverage gaps
        """
        cov = self._cov_data
        if not cov:
            # Fall back to runner heuristic
            runner = self._gen_data.get('runner', {})
            return {
                'available':    False,
                'estimated_branch_pct': runner.get('estimated_branch_coverage', 0),
                'source':       'runner_estimate',
            }

        summary = cov.get('summary', {})
        return {
            'available':        True,
            'avg_stmt_pct':     summary.get('avg_stmt_pct', 0),
            'avg_branch_pct':   summary.get('avg_branch_pct', 0),
            'passing_target':   summary.get('passing_target', 0),
            'failing_target':   summary.get('failing_target', 0),
            'mcdc_required_fns':summary.get('mcdc_required_fns', []),
            'coverage_gaps':    len(cov.get('gaps', [])),
            'asil_breakdown':   cov.get('asil_breakdown', {}),
            'data_source':      summary.get('data_source', 'static_estimate'),
            'top_gaps':         cov.get('gaps', [])[:5],
        }

    def _cost_metrics(self) -> dict:
        """
        7. Cost/effort metrics:
           - Time saved by cache
           - Estimated manual testing hours avoided
           - Estimation model values
        """
        summary   = self._gen_data.get('summary', {})
        est       = self._gen_data.get('estimation', {})
        time_saved= summary.get('time_saved_sec', 0)
        total_fn  = max(summary.get('total', 1), 1)
        tests     = self._gen_data.get('runner', {}).get('total_tests', 0)

        # Cost: assume manual test writing at $80/hr, 20 min/test
        manual_cost = tests * (20/60) * 80
        # NexTest cost: pipeline time (assume 5 min average per run) * $80/hr
        nextest_cost= total_fn * (0.5/60) * 80
        savings     = max(0, manual_cost - nextest_cost)

        pert = est.get('pert', {})
        pert_mean = round(
            (pert.get('optimistic', 8) +
             4 * pert.get('most_likely', 12.5) +
             pert.get('pessimistic', 25)) / 6, 1
        ) if pert else 0

        return {
            'time_saved_sec':      time_saved,
            'time_saved_min':      round(time_saved / 60, 1),
            'manual_cost_usd':     round(manual_cost, 0),
            'nextest_cost_usd':    round(nextest_cost, 0),
            'estimated_savings':   round(savings, 0),
            'roi_pct':             round(savings / max(nextest_cost, 1) * 100, 0),
            'pert_estimate_hrs':   pert_mean,
            'ratio_min_per_fn':    round(time_saved / 60 / total_fn, 2),
            'delphi_consensus':    est.get('delphi', {}).get('consensus', 0),
        }

    # ── Main build ────────────────────────────────────────────────────────────

    def build_report(self) -> dict:
        sections = {
            'project_progress': self._project_progress(),
            'test_progress':    self._test_progress(),
            'product_quality':  self._product_quality(),
            'defect_metrics':   self._defect_metrics(),
            'risk_metrics':     self._risk_metrics(),
            'coverage_metrics': self._coverage_metrics(),
            'cost_metrics':     self._cost_metrics(),
        }

        # Gate: all green?
        gates = {
            'test_progress': sections['test_progress'].get('status') == 'PASS',
            'product_quality': sections['product_quality'].get('quality_status') == 'GOOD',
            'defects':       sections['defect_metrics'].get('critical_open', 0) == 0,
            'risks':         sections['risk_metrics'].get('status') == 'PASS',
            'coverage':      sections['coverage_metrics'].get('failing_target', 1) == 0,
        }
        all_green = all(gates.values())

        return {
            'meta': {
                'report_type': 'Test Progress Report (ISO/IEC/IEEE 29119-3)',
                'date':        _DATE(),
                'generated':   _TS(),
                'version':     'NexTest v4',
            },
            'gate_summary': {
                'overall':  'PASS' if all_green else 'FAIL',
                'gates':    gates,
            },
            **sections,
        }

    def save(self, report: dict, output_path: str = 'reports/monitor_report.json'):
        os.makedirs(os.path.dirname(output_path) or '.', exist_ok=True)
        with open(output_path, 'w', encoding='utf-8') as f:
            json.dump(report, f, indent=2)
        return output_path

    # ── HTML Progress Report (29119-3) ────────────────────────────────────────

    def progress_report_html(self, report: dict) -> str:
        gate_color = '#22c55e' if report['gate_summary']['overall'] == 'PASS' else '#ef4444'
        tp   = report.get('test_progress', {})
        dq   = report.get('product_quality', {})
        dm   = report.get('defect_metrics', {})
        rm   = report.get('risk_metrics', {})
        cm   = report.get('coverage_metrics', {})
        cost = report.get('cost_metrics', {})
        pp   = report.get('project_progress', {})

        def metric(label, value, unit='', color='#38bdf8'):
            return f'''
            <div class="metric-card">
              <div class="metric-val" style="color:{color}">{value}<span class="metric-unit">{unit}</span></div>
              <div class="metric-label">{label}</div>
            </div>'''

        def section(title, icon, *cards):
            return f'''
            <div class="section">
              <h2>{icon} {title}</h2>
              <div class="metric-row">{''.join(cards)}</div>
            </div>'''

        html = f'''<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8">
<title>NexTest — Test Progress Report</title>
<style>
  body {{ font-family: 'Segoe UI', sans-serif; background:#0f172a; color:#e2e8f0; margin:0; padding:24px; }}
  h1   {{ color:#38bdf8; margin-bottom:4px; }}
  h2   {{ color:#94a3b8; font-size:1rem; text-transform:uppercase; letter-spacing:2px; margin:24px 0 12px; }}
  .gate-banner {{ background:{gate_color}22; border:1px solid {gate_color}; border-radius:8px;
                  padding:12px 20px; margin:16px 0; display:flex; align-items:center; gap:12px; }}
  .gate-label  {{ font-size:1.4rem; font-weight:bold; color:{gate_color}; }}
  .section     {{ background:#1e293b; border-radius:10px; padding:20px; margin-bottom:16px; }}
  .metric-row  {{ display:flex; flex-wrap:wrap; gap:12px; }}
  .metric-card {{ background:#0f172a; border-radius:8px; padding:14px 18px; min-width:130px; }}
  .metric-val  {{ font-size:1.8rem; font-weight:bold; }}
  .metric-unit {{ font-size:0.9rem; color:#64748b; margin-left:2px; }}
  .metric-label{{ font-size:0.75rem; color:#64748b; margin-top:4px; }}
  .gate-row    {{ display:flex; flex-wrap:wrap; gap:8px; margin-top:8px; }}
  .gate-badge  {{ padding:4px 12px; border-radius:20px; font-size:0.8rem; font-weight:600; }}
  .gate-pass   {{ background:#22c55e22; color:#22c55e; border:1px solid #22c55e; }}
  .gate-fail   {{ background:#ef444422; color:#ef4444; border:1px solid #ef4444; }}
  .meta        {{ color:#475569; font-size:0.85rem; margin-bottom:20px; }}
</style>
</head>
<body>
<h1>📊 Test Progress Report</h1>
<div class="meta">ISO/IEC/IEEE 29119-3 · {report["meta"]["date"]} · NexTest v4</div>

<div class="gate-banner">
  <div class="gate-label">Overall: {report["gate_summary"]["overall"]}</div>
  <div class="gate-row">
    {''.join(
        f'<span class="gate-badge {"gate-pass" if v else "gate-fail"}">{k.replace("_"," ").title()}</span>'
        for k, v in report["gate_summary"]["gates"].items()
    )}
  </div>
</div>

{section("1. Project Progress", "🗓️",
    metric("Sprints Done", pp.get("done",0)),
    metric("In Progress", pp.get("in_progress",0), color="#f59e0b"),
    metric("Overall %", pp.get("overall_pct",0), "%"),
    metric("Schedule", pp.get("schedule_status","?"), color=gate_color),
)}

{section("2. Test Progress", "🧪",
    metric("Functions", tp.get("functions_processed",0)),
    metric("Tests Generated", tp.get("tests_generated",0), color="#22c55e"),
    metric("Hit Rate", tp.get("hit_rate_pct",0), "%"),
    metric("Failed", tp.get("failed",0), color="#ef4444" if tp.get("failed",0)>0 else "#22c55e"),
    metric("Regression Open", tp.get("regression_open",0), color="#f59e0b"),
    metric("Completion", tp.get("completion_pct",0), "%"),
)}

{section("3. Product Quality", "🏆",
    metric("Quality Score", dq.get("quality_score",0), "/100"),
    metric("Avg Complexity", dq.get("avg_complexity",0)),
    metric("Max Complexity", dq.get("max_complexity",0), color="#ef4444" if dq.get("max_complexity",0)>15 else "#22c55e"),
    metric("AUTOSAR Flags", dq.get("high_autosar_flags",0), color="#f59e0b"),
    metric("ASIL Unknown", dq.get("asil_unknown_count",0), color="#f59e0b"),
)}

{section("4. Defect Metrics", "🐛",
    metric("Total", dm.get("total",0)),
    metric("Open", dm.get("open",0), color="#f59e0b"),
    metric("DRE", dm.get("defect_removal_efficiency",0), "%", "#22c55e"),
    metric("MTTR", dm.get("mean_time_to_resolve_days","—"), "d"),
    metric("Density", dm.get("defect_density",0), "/fn"),
    metric("Critical Open", dm.get("critical_open",0), color="#ef4444" if dm.get("critical_open",0)>0 else "#22c55e"),
)}

{section("5. Risk Metrics", "⚠️",
    metric("Total Risks", rm.get("total",0)),
    metric("Critical", rm.get("critical",0), color="#ef4444" if rm.get("critical",0)>0 else "#22c55e"),
    metric("Open High+", rm.get("open_high_critical",0), color="#f59e0b"),
)}

{section("6. Coverage Metrics", "📐",
    metric("Avg Stmt", cm.get("avg_stmt_pct",0), "%"),
    metric("Avg Branch", cm.get("avg_branch_pct",0), "%"),
    metric("Passing Target", cm.get("passing_target",0)),
    metric("Failing Target", cm.get("failing_target",0), color="#ef4444" if cm.get("failing_target",0)>0 else "#22c55e"),
    metric("Coverage Gaps", cm.get("coverage_gaps",0)),
)}

{section("7. Cost / Effort", "💰",
    metric("Time Saved", cost.get("time_saved_min",0), "min"),
    metric("Est. Savings", f'${cost.get("estimated_savings",0):,.0f}'),
    metric("ROI", cost.get("roi_pct",0), "%", "#22c55e"),
    metric("PERT Estimate", cost.get("pert_estimate_hrs",0), "hrs"),
)}

</body>
</html>'''
        return html

    def close(self):
        if self._db_conn:
            self._db_conn.close()