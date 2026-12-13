"""
add_integration_tab.py — one-time patcher.
Adds an "Integration Helper" tab to nextest_dashboard.html:
  - nav button
  - tab panel (summary cards + searchable function table)
  - renderIntegration() wired into renderAll()
  - upload handler taught to recognize integration_report.json

Safe to re-run: it removes its own previous injection first.
"""
import re

DASHBOARD = 'nextest_dashboard.html'

with open(DASHBOARD, 'r', encoding='utf-8') as f:
    html = f.read()

# ── 0. Strip any previous injection from this script (idempotent re-run) ──
html = re.sub(r'<!-- INTEGRATION_TAB_START -->.*?<!-- INTEGRATION_TAB_END -->\n?', '', html, flags=re.DOTALL)
html = re.sub(r'// INTEGRATION_JS_START.*?// INTEGRATION_JS_END\n?', '', html, flags=re.DOTALL)

# ── 1. Nav button ──
nav_button = '<!-- INTEGRATION_TAB_START --><button data-tab="integration">Integration Helper</button><!-- INTEGRATION_TAB_END -->\n'
html = html.replace(
    '<button data-tab="defects">Defects</button>',
    '<button data-tab="defects">Defects</button>\n' + nav_button
)

# ── 2. Tab panel HTML (summary cards + table + filter box) ──
panel_html = '''
<!-- ══════════════════════════════ INTEGRATION HELPER ════════════════════════ -->
<div class="tab-panel" id="tab-integration">
  <div class="grid-4">
    <div class="card"><h3>Functions Indexed</h3><div class="big" id="ig-total">&mdash;</div></div>
    <div class="card"><h3>Modules Scanned</h3><div class="big" style="color:var(--accent)" id="ig-modules">&mdash;</div></div>
    <div class="card"><h3>Integration Points</h3><div class="big" style="color:var(--yellow)" id="ig-points">&mdash;</div><div class="sub">Functions used across module boundaries</div></div>
    <div class="card"><h3>Unreferenced</h3><div class="big" style="color:var(--muted)" id="ig-unref">&mdash;</div><div class="sub">Defined but never called elsewhere</div></div>
  </div>
  <div class="card-full">
    <h2>Cross-Module Function Index</h2>
    <div style="margin-bottom:10px;display:flex;gap:8px;align-items:center">
      <input id="ig-filter" type="text" placeholder="Filter by function name or module..."
        style="flex:1;background:var(--surface2);border:1px solid var(--border);color:var(--text);padding:7px 10px;border-radius:6px;font-size:13px" />
      <label style="font-size:12px;color:var(--muted);display:flex;align-items:center;gap:6px">
        <input type="checkbox" id="ig-only-cross" /> Integration points only
      </label>
    </div>
    <table>
      <thead><tr><th>Function</th><th>Defined In</th><th>Cross-Module Refs</th><th>Total Refs</th></tr></thead>
      <tbody id="ig-table"></tbody>
    </table>
  </div>
  <div class="card-full" id="ig-detail-card" style="display:none">
    <h2 id="ig-detail-title">Function Detail</h2>
    <div id="ig-detail-body"></div>
  </div>
</div>
'''
html = html.replace('<div class="tab-panel" id="tab-defects">', panel_html + '\n<div class="tab-panel" id="tab-defects">')

# ── 3. Teach the upload handler about integration reports ──
html = html.replace(
    "else if (name.includes('stor'))  { STATE.stories    = data; }",
    "else if (name.includes('stor'))  { STATE.stories    = data; }\n"
    "      else if (name.includes('integration')) { STATE.integration = data; }"
)

# ── 4. Wire renderIntegration() into renderAll() ──
html = html.replace(
    'function renderAll() {\n  renderOverview();',
    'function renderAll() {\n  renderIntegration();\n  renderOverview();'
)

# ── 5. Add STATE.integration to initial STATE object ──
html = html.replace(
    "defects: JSON.parse(localStorage.getItem('nextest_defects') || '[]'),",
    "integration: null,\n  defects: JSON.parse(localStorage.getItem('nextest_defects') || '[]'),"
)

# ── 6. The render function itself + click-to-detail behaviour ──
render_js = '''
// INTEGRATION_JS_START
function renderIntegration() {
  const ig = STATE.integration;
  const tb = document.getElementById('ig-table');
  if (!ig) {
    set('ig-total', '\u2014'); set('ig-modules', '\u2014'); set('ig-points', '\u2014'); set('ig-unref', '\u2014');
    if (tb) tb.innerHTML = '<tr><td colspan="4" style="color:var(--muted)">No integration report loaded. Run integration_helper.py then load integration_report.json via Load Reports.</td></tr>';
    return;
  }
  const s = ig.summary || {};
  set('ig-total', s.total_functions ?? '\u2014');
  set('ig-modules', s.total_modules ?? '\u2014');
  set('ig-points', s.integration_points ?? '\u2014');
  const fns = ig.functions || [];
  const unref = fns.filter(f => (f.total_references||0) === 0).length;
  set('ig-unref', unref);

  function rowsFor(list) {
    return list.map((f, idx) => {
      const d = f.defined_in || {};
      const crossCount = (f.cross_module_references||[]).length;
      return `<tr style="cursor:pointer" onclick="showIntegrationDetail(${idx})" data-fnname="${f.name.toLowerCase()}" data-module="${(d.module||'').toLowerCase()}">
        <td><code>${f.name}</code></td>
        <td style="font-size:12px;color:var(--muted)">${d.module||'?'} <span style="color:var(--border)">/</span> ${d.file||'?'}:${d.line||'?'}</td>
        <td>${crossCount>0 ? `<span class="pill pill-blue">${crossCount} module${crossCount>1?'s':''}</span>` : '<span style="color:var(--muted)">\u2014</span>'}</td>
        <td>${f.total_references ?? 0}</td>
      </tr>`;
    }).join('');
  }

  window._igFunctions = fns;
  tb.innerHTML = rowsFor(fns) || '<tr><td colspan="4" style="color:var(--muted)">No functions indexed.</td></tr>';

  const filterInput = document.getElementById('ig-filter');
  const crossOnly = document.getElementById('ig-only-cross');
  function applyFilter() {
    const q = (filterInput.value||'').toLowerCase();
    const onlyCross = crossOnly.checked;
    const filtered = fns.filter(f => {
      const d = f.defined_in||{};
      const matchesText = !q || f.name.toLowerCase().includes(q) || (d.module||'').toLowerCase().includes(q);
      const matchesCross = !onlyCross || (f.cross_module_references||[]).length > 0;
      return matchesText && matchesCross;
    });
    window._igFunctions = filtered;
    tb.innerHTML = rowsFor(filtered) || '<tr><td colspan="4" style="color:var(--muted)">No matches.</td></tr>';
  }
  filterInput.oninput = applyFilter;
  crossOnly.onchange = applyFilter;
}

function showIntegrationDetail(idx) {
  const f = (window._igFunctions||[])[idx];
  if (!f) return;
  const card = document.getElementById('ig-detail-card');
  card.style.display = 'block';
  document.getElementById('ig-detail-title').textContent = f.name + '()';
  const d = f.defined_in||{};
  const crossRefs = f.cross_module_references||[];
  const sameRefs = f.same_module_references||[];
  const alsoDefs = f.also_defined_in||[];
  document.getElementById('ig-detail-body').innerHTML = `
    <div style="margin-bottom:14px">
      <div class="section-hdr" style="margin-top:0">Definition</div>
      <div style="font-size:13px"><span class="tag doip">${d.module||'?'}</span> <code>${d.file}:${d.line}</code></div>
      <div class="gherkin" style="margin-top:8px;max-height:80px">${(d.signature||'').replace(/</g,'&lt;')}</div>
      ${alsoDefs.length ? `<div style="margin-top:8px;color:var(--yellow);font-size:12px">\u26a0 Also defined in ${alsoDefs.length} other location(s) \u2014 check for name collision: ${alsoDefs.map(a=>a.module+':'+a.file+':'+a.line).join(', ')}</div>` : ''}
    </div>
    <div style="margin-bottom:14px">
      <div class="section-hdr">Cross-Module References (${crossRefs.length})</div>
      ${crossRefs.length ? `<table><thead><tr><th>Module</th><th>File</th><th>Line</th><th>Context</th></tr></thead><tbody>
        ${crossRefs.map(r=>`<tr><td><span class="tag doip">${r.module}</span></td><td style="font-size:12px">${r.file}</td><td>${r.line}</td><td style="font-size:11px;color:var(--muted);font-family:monospace">${(r.snippet||'').replace(/</g,'&lt;')}</td></tr>`).join('')}
      </tbody></table>` : '<div style="color:var(--muted);font-size:13px">No cross-module references found \u2014 this function is not currently used outside its own module.</div>'}
    </div>
    <div>
      <div class="section-hdr">Same-Module References (${sameRefs.length})</div>
      ${sameRefs.length ? `<table><thead><tr><th>File</th><th>Line</th><th>Context</th></tr></thead><tbody>
        ${sameRefs.map(r=>`<tr><td style="font-size:12px">${r.file}</td><td>${r.line}</td><td style="font-size:11px;color:var(--muted);font-family:monospace">${(r.snippet||'').replace(/</g,'&lt;')}</td></tr>`).join('')}
      </tbody></table>` : '<div style="color:var(--muted);font-size:13px">None.</div>'}
    </div>
  `;
  card.scrollIntoView({behavior:'smooth', block:'nearest'});
}
// INTEGRATION_JS_END
'''

last_script_end = html.rfind('</script>')
html = html[:last_script_end] + render_js + html[last_script_end:]

with open(DASHBOARD, 'w', encoding='utf-8') as f:
    f.write(html)

print('Patched! "Integration Helper" tab added to ' + DASHBOARD)
print('Next: python integration_helper.py --module <name>=<path> ... then Load Reports -> integration_report.json')
