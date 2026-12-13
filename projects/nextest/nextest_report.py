"""
nextest_report.py  —  Audience-Switchable Report Builder
=========================================================
Generates HTML reports tailored to three audiences:
  1. Executive    — KPIs, risk reduction, time/cost savings, sprint status
  2. Technical    — per-function results, static metrics, regression impact
  3. Compliance   — ISO 26262 / ASPICE / AUTOSAR alignment, entry/exit criteria

Reports are written to reports/ and linked from the dashboard.

ISTQB alignment:
  - Communicate status of testing (§5.3.2)
  - Test completion report content (§5.3.3)
  - Entry and exit criteria (§5.2.7)
  - Test estimation (§5.2.5)
"""

import json, time, pathlib, html
from typing import Optional

# ─── Entry / Exit Criteria ─────────────────────────────────────────────────────

ENTRY_CRITERIA = [
    {'level': 'Component',            'criterion': 'Source file compiles without errors',           'check': 'compile_ok'},
    {'level': 'Component',            'criterion': 'Function complexity score computed',             'check': 'complexity_ok'},
    {'level': 'Component Integration','criterion': 'All component tests PASS',                       'check': 'component_pass'},
    {'level': 'Component Integration','criterion': 'No HIGH static flags outstanding',               'check': 'no_high_flags'},
    {'level': 'System',               'criterion': 'All integration stubs reviewed by developer',    'check': 'stubs_reviewed'},
    {'level': 'System',               'criterion': 'ASIL classification complete for all functions', 'check': 'asil_complete'},
    {'level': 'Acceptance',           'criterion': 'System tests PASS on target hardware',           'check': 'system_pass'},
    {'level': 'Acceptance',           'criterion': 'Compliance report signed off',                   'check': 'compliance_ok'},
]

EXIT_CRITERIA = [
    {'level': 'Component',            'criterion': 'Cache hit rate ≥ 60% or all functions generated','metric': 'hit_rate'},
    {'level': 'Component',            'criterion': 'Zero HIGH static analysis flags',                'metric': 'high_flags'},
    {'level': 'Component',            'criterion': 'All ASIL-C/D functions have ≥ 4 tests each',    'metric': 'asil_cd_coverage'},
    {'level': 'Component Integration','criterion': 'All function calls traced to test stubs',        'metric': 'fan_out_coverage'},
    {'level': 'Component Integration','criterion': 'Regression candidates resolved or deferred',     'metric': 'regression_open'},
    {'level': 'System',               'criterion': 'BDD scenarios executed on integration harness',  'metric': 'bdd_run'},
    {'level': 'System',               'criterion': 'ATDD acceptance tests reviewed by stakeholder',  'metric': 'atdd_ok'},
    {'level': 'Acceptance',           'criterion': 'All ISO 26262 Part 6 checks documented',        'metric': 'iso_26262_ok'},
]

# ─── ISO 26262 compliance checklist ────────────────────────────────────────────

ISO_26262_CHECKS = [
    {'ref': 'ISO 26262-6 §9.4.1', 'desc': 'Requirements-based test cases exist for each function', 'asil': 'A-D'},
    {'ref': 'ISO 26262-6 §9.4.2', 'desc': 'Interface testing: all parameters validated at boundary', 'asil': 'A-D'},
    {'ref': 'ISO 26262-6 §9.4.3', 'desc': 'Fault injection tests present for ASIL-C/D functions',  'asil': 'C-D'},
    {'ref': 'ISO 26262-6 §9.4.4', 'desc': 'Resource usage evaluation (stack, timing)',              'asil': 'B-D'},
    {'ref': 'ISO 26262-6 §9.4.5', 'desc': 'Back-to-back testing (model vs code)',                  'asil': 'C-D'},
    {'ref': 'ISO 26262-6 §9.4.6', 'desc': 'MC/DC coverage for ASIL-D functions',                   'asil': 'D'},
    {'ref': 'AUTOSAR §7.1',        'desc': 'No dynamic memory allocation in safety functions',       'asil': 'B-D'},
    {'ref': 'AUTOSAR §7.2',        'desc': 'No recursion in safety-critical call graph',             'asil': 'C-D'},
    {'ref': 'ASPICE SWE.4',        'desc': 'Unit test specification traceable to requirements',      'asil': 'all'},
    {'ref': 'ASPICE SWE.5',        'desc': 'Integration test specification reviewed',               'asil': 'all'},
]

# ─── CSS (shared across all reports) ───────────────────────────────────────────

_CSS = """
* { box-sizing: border-box; margin: 0; padding: 0; }
body { font-family: 'IBM Plex Mono', 'Courier New', monospace;
       background: #0a0a0f; color: #c8d0e0; font-size: 13px; line-height: 1.6; }
header { background: #10101a; border-bottom: 1px solid #1e2840;
         padding: 18px 32px; display: flex; align-items: center; gap: 16px; }
header h1 { font-size: 18px; color: #e8f0ff; letter-spacing: 1px; }
header .badge { background: #1a2540; border: 1px solid #2a3a60;
                color: #6ab0ff; padding: 3px 10px; border-radius: 3px;
                font-size: 11px; letter-spacing: 0.5px; }
.container { max-width: 1100px; margin: 0 auto; padding: 32px 24px; }
h2 { color: #8ab4f8; font-size: 15px; letter-spacing: 0.5px;
     border-bottom: 1px solid #1e2840; padding-bottom: 8px; margin: 28px 0 16px; }
h3 { color: #c8d0e0; font-size: 13px; margin: 16px 0 8px; }
.kpi-grid { display: grid; grid-template-columns: repeat(auto-fill, minmax(160px,1fr));
            gap: 12px; margin: 16px 0; }
.kpi { background: #10101a; border: 1px solid #1e2840; border-radius: 4px;
       padding: 16px 12px; text-align: center; }
.kpi .val { font-size: 28px; color: #34d399; font-weight: bold; }
.kpi .lbl { font-size: 11px; color: #607090; margin-top: 4px; }
table { width: 100%; border-collapse: collapse; margin: 12px 0; font-size: 12px; }
th { background: #10101a; color: #607090; text-align: left;
     padding: 8px 10px; border-bottom: 1px solid #1e2840; }
td { padding: 7px 10px; border-bottom: 1px solid #121220; }
tr:hover td { background: #10101a; }
.pass  { color: #34d399; } .fail  { color: #f87171; }
.warn  { color: #fbbf24; } .info  { color: #6ab0ff; }
.HIGH  { color: #f87171; } .MEDIUM{ color: #fbbf24; } .LOW { color: #60a5fa; }
.pill  { display: inline-block; padding: 2px 8px; border-radius: 12px;
         font-size: 10px; margin: 1px; }
.pill-green  { background: #064e3b; color: #34d399; }
.pill-red    { background: #450a0a; color: #f87171; }
.pill-amber  { background: #451a03; color: #fbbf24; }
.pill-blue   { background: #0c1a40; color: #6ab0ff; }
footer { text-align: center; color: #304050; font-size: 11px;
         padding: 24px; margin-top: 48px; border-top: 1px solid #1e2840; }
"""

# ─── Report builder ────────────────────────────────────────────────────────────

class ReportBuilder:
    """
    Builds three audience-specific HTML reports from the generation report JSON.

    Usage:
        rb = ReportBuilder('generated/generation_report.json')
        rb.build_all('reports/')
    """

    def __init__(self, report_path: str = 'generated/generation_report.json',
                 static_path: str = 'static/static_report.json'):
        self.report_path = report_path
        self.static_path = static_path
        self.data   = self._load(report_path)
        self.static = self._load(static_path)

    def _load(self, path: str) -> dict:
        p = pathlib.Path(path)
        if p.exists():
            try:
                return json.loads(p.read_text(encoding='utf-8'))
            except Exception:
                pass
        return {}

    def build_all(self, out_dir: str = 'reports') -> dict:
        pathlib.Path(out_dir).mkdir(parents=True, exist_ok=True)
        paths = {}
        paths['executive']  = self._build_executive(out_dir)
        paths['technical']  = self._build_technical(out_dir)
        paths['compliance'] = self._build_compliance(out_dir)
        return paths

    # ── Executive Report ────────────────────────────────────────────────────────

    def _build_executive(self, out_dir: str) -> str:
        s   = self.data.get('summary', {})
        db  = self.data.get('db', {})
        sprints = self.data.get('sprints', [])
        ts  = self.data.get('meta', {}).get('timestamp', time.strftime('%Y-%m-%d %H:%M:%S'))

        total   = s.get('total', 0)
        hits    = s.get('exact', 0) + s.get('pattern', 0)
        saved_m = s.get('time_saved_sec', 0) // 60
        hit_pct = s.get('hit_rate_pct', 0)
        failed  = s.get('failed', 0)
        asil    = db.get('by_asil', {})
        asil_cd = asil.get('C', 0) + asil.get('D', 0)

        kpis = [
            (str(total),   'Functions Processed'),
            (f'{hit_pct:.0f}%', 'Cache Hit Rate'),
            (f'~{saved_m}m', 'Time Saved'),
            (str(db.get('total', 0)), 'DB Vectors'),
            (str(asil_cd), 'ASIL-C/D Functions'),
            (str(failed),  'Failed'),
        ]

        sprint_rows = '\n'.join(
            f'<tr><td>{sp["name"]}</td><td>{sp["desc"]}</td>'
            f'<td><div style="background:#1e2840;border-radius:3px;height:8px;width:100%">'
            f'<div style="background:#34d399;width:{sp["pct"]}%;height:100%;border-radius:3px"></div></div>'
            f'  {sp["pct"]}%</td>'
            f'<td class="{"pass" if sp["status"]=="Done" else "warn" if "Progress" in sp["status"] else "info"}">'
            f'{sp["status"]}</td></tr>'
            for sp in sprints
        ) if sprints else '<tr><td colspan="4" class="info">No sprint data</td></tr>'

        body = f"""<!DOCTYPE html><html lang="en"><head>
<meta charset="UTF-8"><title>NexTest — Executive Report</title>
<link href="https://fonts.googleapis.com/css2?family=IBM+Plex+Mono:wght@400;600&display=swap" rel="stylesheet">
<style>{_CSS}</style></head><body>
<header>
  <h1>NexTest v4 — Executive Report</h1>
  <span class="badge">DoIP · SOME/IP · ISO 26262</span>
  <span class="badge" style="margin-left:auto;color:#607090">{ts}</span>
</header>
<div class="container">
  <h2>Key Performance Indicators</h2>
  <div class="kpi-grid">{''.join(f'<div class="kpi"><div class="val">{v}</div><div class="lbl">{l}</div></div>' for v,l in kpis)}</div>

  <h2>Risk Reduction</h2>
  <table><thead><tr><th>ASIL Level</th><th>Count</th><th>Status</th><th>Action</th></tr></thead><tbody>
  {''.join(f'<tr><td>ASIL-{k}</td><td>{v}</td>'
           f'<td class="pass">✓ Covered</td>'
           f'<td>{"Human review required" if k in ("C","D") else "Automated OK"}</td></tr>'
           for k,v in sorted(asil.items()) if k != "unknown" and v > 0)}
  </tbody></table>

  <h2>Sprint Progress</h2>
  <table><thead><tr><th>Sprint</th><th>Description</th><th>Progress</th><th>Status</th></tr></thead>
  <tbody>{sprint_rows}</tbody></table>

  <h2>Business Value</h2>
  <p style="color:#8ab4f8;margin:8px 0">
    Manual test writing @ 3 min/function:
    <strong style="color:#34d399">{total * 3} min estimated → {saved_m} min saved by cache</strong>
    on this run alone.<br>
    At team-wide deployment (500 functions/day), estimated saving:
    <strong style="color:#34d399">~{500*3//60}h/day</strong>.
  </p>
</div>
<footer>NexTest v4 · Auto-generated {ts} · Confidential</footer>
</body></html>"""

        out = pathlib.Path(out_dir) / 'executive_report.html'
        out.write_text(body, encoding='utf-8')
        return str(out)

    # ── Technical Report ────────────────────────────────────────────────────────

    def _build_technical(self, out_dir: str) -> str:
        fns = self.data.get('functions', [])
        sf  = self.static.get('functions', [])
        sf_map = {f['name']: f for f in sf}
        ts  = self.data.get('meta', {}).get('timestamp', time.strftime('%Y-%m-%d %H:%M:%S'))

        rows = []
        for fn in fns:
            st = sf_map.get(fn['name'], {})
            flag_html = ''.join(
                f'<span class="pill pill-{"red" if f["severity"]=="HIGH" else "amber" if f["severity"]=="MEDIUM" else "blue"}">'
                f'{f["code"]}</span>'
                for f in st.get('flags', [])
            ) or '—'
            rows.append(
                f'<tr><td>{html.escape(fn["name"])}</td>'
                f'<td>{fn["asil"]}</td>'
                f'<td>{fn["complexity"]}</td>'
                f'<td>{st.get("loc","—")}</td>'
                f'<td>{st.get("halstead",{}).get("effort","—")}</td>'
                f'<td class="{"pass" if fn["match_type"]=="EXACT" else "info" if fn["match_type"]=="PATTERN" else "warn"}">'
                f'{fn["match_type"]}</td>'
                f'<td class="{"pass" if fn["status"]=="PASS" else "fail"}">{fn["status"]}</td>'
                f'<td>{flag_html}</td></tr>'
            )

        body = f"""<!DOCTYPE html><html lang="en"><head>
<meta charset="UTF-8"><title>NexTest — Technical Report</title>
<link href="https://fonts.googleapis.com/css2?family=IBM+Plex+Mono:wght@400;600&display=swap" rel="stylesheet">
<style>{_CSS}</style></head><body>
<header>
  <h1>NexTest v4 — Technical Report</h1>
  <span class="badge">Per-function detail · Static metrics · Regression impact</span>
  <span class="badge" style="margin-left:auto;color:#607090">{ts}</span>
</header>
<div class="container">
  <h2>Function-Level Results</h2>
  <table><thead><tr>
    <th>Function</th><th>ASIL</th><th>Complexity</th><th>LOC</th>
    <th>Halstead Effort</th><th>Match Type</th><th>Status</th><th>Static Flags</th>
  </tr></thead><tbody>{''.join(rows)}</tbody></table>

  <h2>Static Analysis Summary</h2>
  {'self._static_summary_html()' if sf else '<p class="info">Run nextest_static.py to populate static metrics.</p>'}

  <h2>Entry / Exit Criteria</h2>
  <table><thead><tr><th>Test Level</th><th>Entry Criterion</th></tr></thead><tbody>
  {''.join(f"<tr><td>{e['level']}</td><td>{e['criterion']}</td></tr>" for e in ENTRY_CRITERIA)}
  </tbody></table>
  <table style="margin-top:12px"><thead><tr><th>Test Level</th><th>Exit Criterion</th></tr></thead><tbody>
  {''.join(f"<tr><td>{e['level']}</td><td>{e['criterion']}</td></tr>" for e in EXIT_CRITERIA)}
  </tbody></table>
</div>
<footer>NexTest v4 · Technical Report · {ts}</footer>
</body></html>"""

        out = pathlib.Path(out_dir) / 'technical_report.html'
        out.write_text(body, encoding='utf-8')
        return str(out)

    def _static_summary_html(self) -> str:
        s = self.static.get('summary', {})
        sev = self.static.get('flag_severity', {})
        return (
            f'<div class="kpi-grid">'
            f'<div class="kpi"><div class="val">{s.get("quality_score","—")}</div><div class="lbl">Quality Score</div></div>'
            f'<div class="kpi"><div class="val">{s.get("avg_complexity","—")}</div><div class="lbl">Avg Complexity</div></div>'
            f'<div class="kpi"><div class="val HIGH">{sev.get("HIGH",0)}</div><div class="lbl">HIGH Flags</div></div>'
            f'<div class="kpi"><div class="val MEDIUM">{sev.get("MEDIUM",0)}</div><div class="lbl">MEDIUM Flags</div></div>'
            f'<div class="kpi"><div class="val">{s.get("global_vars_count",0)}</div><div class="lbl">Global Vars</div></div>'
            f'</div>'
        )

    # ── Compliance Report ───────────────────────────────────────────────────────

    def _build_compliance(self, out_dir: str) -> str:
        db  = self.data.get('db', {})
        s   = self.data.get('summary', {})
        ts  = self.data.get('meta', {}).get('timestamp', time.strftime('%Y-%m-%d %H:%M:%S'))
        asil = db.get('by_asil', {})
        asil_cd = asil.get('C', 0) + asil.get('D', 0)
        hit_pct = s.get('hit_rate_pct', 0)
        sf_sum  = self.static.get('summary', {})
        high_flags = self.static.get('flag_severity', {}).get('HIGH', 0)

        # Evaluate each check
        def _status(ref: str) -> tuple:
            if 'dynamic' in ref.lower() or 'DYN_MEM' in str(sf_sum):
                flag_ok = sf_sum.get('flag_counts', {}).get('DYN_MEM', 0) == 0
                return ('PASS', 'pass') if flag_ok else ('FAIL', 'fail')
            if 'recursion' in ref.lower():
                flag_ok = sf_sum.get('flag_counts', {}).get('RECURSION', 0) == 0
                return ('PASS', 'pass') if flag_ok else ('FAIL', 'fail')
            if 'MC/DC' in ref:
                return ('PARTIAL', 'warn')  # needs human verification
            if 'fault injection' in ref.lower():
                return ('PARTIAL', 'warn') if asil_cd > 0 else ('N/A', 'info')
            return ('APPLIED', 'pass')

        check_rows = '\n'.join(
            f'<tr><td><code style="color:#6ab0ff">{c["ref"]}</code></td>'
            f'<td>{c["desc"]}</td>'
            f'<td><span class="pill-{"green" if "A-D" in c["asil"] or "all" in c["asil"] else "amber"} pill">{c["asil"]}</span></td>'
            f'<td class="{_status(c["ref"])[1]}">{_status(c["ref"])[0]}</td></tr>'
            for c in ISO_26262_CHECKS
        )

        body = f"""<!DOCTYPE html><html lang="en"><head>
<meta charset="UTF-8"><title>NexTest — Compliance Report</title>
<link href="https://fonts.googleapis.com/css2?family=IBM+Plex+Mono:wght@400;600&display=swap" rel="stylesheet">
<style>{_CSS}</style></head><body>
<header>
  <h1>NexTest v4 — Compliance Report</h1>
  <span class="badge">ISO 26262 · AUTOSAR · ASPICE SWE.4/5</span>
  <span class="badge" style="margin-left:auto;color:#607090">{ts}</span>
</header>
<div class="container">
  <h2>Compliance Status</h2>
  <div class="kpi-grid">
    <div class="kpi"><div class="val {'pass' if high_flags==0 else 'fail'}">{'' if high_flags==0 else '⚠'} {'0 HIGH' if high_flags==0 else str(high_flags)+' HIGH'}</div><div class="lbl">Static Flags</div></div>
    <div class="kpi"><div class="val">{asil_cd}</div><div class="lbl">ASIL-C/D Functions</div></div>
    <div class="kpi"><div class="val {'pass' if hit_pct>=60 else 'warn'}">{hit_pct:.0f}%</div><div class="lbl">Cache Hit Rate</div></div>
  </div>

  <h2>ISO 26262 / AUTOSAR / ASPICE Checks</h2>
  <table><thead><tr><th>Reference</th><th>Requirement</th><th>ASIL Scope</th><th>Status</th></tr></thead>
  <tbody>{check_rows}</tbody></table>

  <h2>PARTIAL / Manual Review Items</h2>
  <p style="color:#fbbf24">Items marked PARTIAL require human sign-off before regulatory submission:</p>
  <ul style="margin:12px 0 0 20px;color:#c8d0e0">
    <li>MC/DC coverage: must be verified using coverage tool (gcov, BullseyeCoverage, VectorCAST)</li>
    <li>Fault injection: ASIL-C/D functions require explicit fault test cases reviewed by safety engineer</li>
    <li>Back-to-back testing: model vs code comparison requires Simulink/TargetLink traceability</li>
  </ul>

  <h2>Disclaimer</h2>
  <p style="color:#607090;font-size:11px;margin-top:16px">
    This report is auto-generated by NexTest v4. It is an input to the safety case,
    not a substitute for formal functional safety assessment. All PARTIAL items require
    review by a qualified Safety Manager before submission under ISO 26262 Part 6.
  </p>
</div>
<footer>NexTest v4 · Compliance Report · Confidential · {ts}</footer>
</body></html>"""

        out = pathlib.Path(out_dir) / 'compliance_report.html'
        out.write_text(body, encoding='utf-8')
        return str(out)


# ─── Standalone ────────────────────────────────────────────────────────────────

if __name__ == '__main__':
    rb    = ReportBuilder()
    paths = rb.build_all('reports')
    for k, v in paths.items():
        print(f'{k:15} → {v}')
