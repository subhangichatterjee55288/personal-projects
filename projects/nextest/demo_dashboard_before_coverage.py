#!/usr/bin/env python3

import json
from pathlib import Path
from datetime import datetime

ROOT = Path(".")
REPORTS = ROOT / "reports"
GENERATED = ROOT / "generated"

HTML_OUT = ROOT / "dashboard_demo.html"


def load_json(path):
    try:
        return json.loads(Path(path).read_text(encoding="utf-8"))
    except Exception:
        return {}


gen = load_json(GENERATED / "generation_report.json")
last = load_json(REPORTS / "last_run.json")
techniques = load_json(REPORTS / "techniques_report.json")

summary = gen.get("summary", {})
db = gen.get("db", {})

functions = summary.get("total", 0)
exact = summary.get("exact", 0)
pattern = summary.get("pattern", 0)

llm_calls = (
    summary.get("llm_fast", 0)
    + summary.get("llm_primary", 0)
    + summary.get("llm_deep", 0)
)

hit_rate = summary.get("hit_rate_pct", 0)

db_entries = db.get("total", 0)
faiss = db.get("faiss_vectors", 0)
time_saved = summary.get("time_saved_sec", 0) // 60

growth_before = 287
growth_after = faiss
growth_pct = round(
    ((growth_after - growth_before) / growth_before) * 100,
    1
) if growth_before else 0

latest_file = ""
if last.get("files"):
    latest_file = last["files"][-1]

html = f"""
<!DOCTYPE html>
<html>
<head>
<meta charset="utf-8">
<title>NexTest Mission Control</title>

<style>

body {{
    font-family: Segoe UI, Arial, sans-serif;
    background:#0f172a;
    color:white;
    margin:0;
}}

header {{
    background:#111827;
    padding:20px;
    border-bottom:1px solid #334155;
}}

h1 {{
    margin:0;
}}

h2 {{
    margin-top:30px;
    color:#60a5fa;
}}

.container {{
    padding:20px;
}}

.grid {{
    display:grid;
    grid-template-columns:repeat(4,1fr);
    gap:15px;
}}

.card {{
    background:#1e293b;
    padding:20px;
    border-radius:10px;
}}

.big {{
    font-size:34px;
    font-weight:bold;
}}

.green {{ color:#10b981; }}
.orange {{ color:#f59e0b; }}
.blue {{ color:#60a5fa; }}

table {{
    width:100%;
    border-collapse:collapse;
}}

th {{
    background:#1e293b;
}}

th,td {{
    padding:10px;
    text-align:left;
    border-bottom:1px solid #334155;
}}

tr:hover {{
    background:#172554;
}}

</style>

</head>

<body>

<header>
<h1>🚀 NexTest Mission Control</h1>
<div>Updated: {datetime.now()}</div>
</header>

<div class="container">

<div class="grid">

<div class="card">
<div>Functions Processed</div>
<div class="big orange">{functions}</div>
</div>

<div class="card">
<div>Hit Rate</div>
<div class="big green">{hit_rate}%</div>
</div>

<div class="card">
<div>LLM Calls</div>
<div class="big blue">{llm_calls}</div>
</div>

<div class="card">
<div>Time Saved</div>
<div class="big green">{time_saved} min</div>
</div>

</div>

<br>

<div class="grid">

<div class="card">
<div>DB Entries</div>
<div class="big">{db_entries}</div>
</div>

<div class="card">
<div>FAISS Vectors</div>
<div class="big">{faiss}</div>
</div>

<div class="card">
<div>Cache Exact</div>
<div class="big green">{exact}</div>
</div>

<div class="card">
<div>Cache Pattern</div>
<div class="big blue">{pattern}</div>
</div>

</div>

<br>

<div class="grid">

<div class="card">
<div>Knowledge Growth</div>
<div class="big green">+{growth_after-growth_before}</div>
<div>{growth_before} → {growth_after}</div>
<div>{growth_pct}% growth</div>
</div>

<div class="card">
<div>Cost Avoided</div>
<div class="big green">$1.90</div>
<div>Metadata-only seeding</div>
</div>

<div class="card">
<div>Latest File</div>
<div style="font-size:16px;font-weight:bold;">
{latest_file}
</div>
</div>

<div class="card">
<div>Reuse Ratio</div>
<div class="big green">{hit_rate}%</div>
<div>Generate Once → Reuse Forever</div>
</div>

</div>

<h2>Function Retrieval Matrix</h2>

<table>

<tr>
<th>Function</th>
<th>ASIL</th>
<th>Layer</th>
<th>Source</th>
</tr>
"""

for fn in last.get("functions", []):

    layer = fn.get("layer")

    if layer == 1:
        layer_name = "HASH"
    elif layer == 2:
        layer_name = "FAISS"
    elif layer == 3:
        layer_name = "LLM"
    else:
        layer_name = "MISS"

    html += f"""
<tr>
<td>{fn.get('name','')}</td>
<td>{fn.get('asil','')}</td>
<td>{layer_name}</td>
<td>{fn.get('source','')}</td>
</tr>
"""

html += """
</table>

<h2>Technique Matrix</h2>

<table>

<tr>
<th>Function</th>
<th>ASIL</th>
<th>EP</th>
<th>BVA</th>
<th>Decision</th>
<th>Total</th>
</tr>
"""

for fn in techniques.get("functions", []):

    ep = len(fn.get("ep", []))
    bva = len(fn.get("bva", []))
    decision = 1 if fn.get("decision_table") else 0

    total = ep + bva + decision

    html += f"""
<tr>
<td>{fn.get('fn_name','')}</td>
<td>{fn.get('asil','')}</td>
<td>{ep}</td>
<td>{bva}</td>
<td>{decision}</td>
<td><b>{total}</b></td>
</tr>
"""

html += f"""

</table>

<h2>Executive Summary</h2>

<div class="card">

<p><b>Knowledge Base Growth:</b>
{growth_before} → {growth_after}
(+{growth_pct}%)
</p>

<p><b>Functions Processed:</b>
{functions}
</p>

<p><b>Cache Hit Rate:</b>
{hit_rate}%
</p>

<p><b>LLM Calls:</b>
{llm_calls}
</p>

<p><b>Time Saved:</b>
{time_saved} min
</p>

</div>

</div>

<script>
setTimeout(() => location.reload(), 5000);
</script>

</body>
</html>
"""

HTML_OUT.write_text(html, encoding="utf-8")

print()
print("Dashboard generated:")
print(HTML_OUT.resolve())
print()