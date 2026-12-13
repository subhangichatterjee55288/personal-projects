#!/usr/bin/env python3
"""
nextest_autogen_v5.py — NexTest Full Intelligence Pipeline v5.0
===============================================================
BUILDS ON v4 (all v4 features preserved):
 Layer1:Hash → Layer2:FAISS → Layer3:LLM
 Static analysis · Regression tracking · HTML reports · Dashboard
 
ADDS Phase 2 modules (new in v5):
 nextest_techniques → EP / BVA / Decision Table / State Transition
 nextest_coverage → Statement / Branch / MC-DC analysis
 nextest_defect → ISO/IEC/IEEE 29119-3 anomaly log
 nextest_risk → ISO 31000 risk register
 nextest_monitor → Test monitoring & control metrics
 nextest_plan → Sprint/release planning
 nextest_checklist → DoIP/AUTOSAR/ISO 26262 checklists
 nextest_stories → User stories & Gherkin .feature files
 
USAGE:
 python nextest_autogen_v5.py --input ..\src\doip_socket.cpp
 python nextest_autogen_v5.py --input ..\src\doip_socket.cpp --asil C -v
 python nextest_autogen_v5.py --input ..\src\doip_socket.cpp --phase2-only
 python nextest_autogen_v5.py --input ..\src\doip_socket.cpp --module risk
 python nextest_autogen_v5.py --input ..\src\doip_socket.cpp --open-dashboard
 python nextest_autogen_v5.py --input ..\src\doip_socket.cpp --list-functions
 python nextest_autogen_v5.py --stats
 python nextest_autogen_v5.py --regression
 python nextest_autogen_v5.py --report
 python nextest_autogen_v5.py --feedback
"""
import sys
 
if sys.platform.startswith("win"):
    sys.stdout.reconfigure(encoding="utf-8")
 
#import os, sys, time, json, argparse, pathlib, webbrowser, importlib
import os, time, json, argparse, pathlib, webbrowser, importlib
from typing import Optional
from datetime import datetime
 
# ── v4 core imports (required) ────────────────────────────────────────────────
from nextest_analyzer import extract_functions, analyse, infer_asil, normalise_body
from nextest_db import NexTestDB, CacheResult
#from nextest_router import route_model, call_ollama, validate, check_ollama
from nextest_router import route_model, call_ollama, validate, check_ollama,score_generated_test
 
VERSION = '6.0'
 
#  Config (same as v4) 
DB_PATH = 'db/nextest_cache.db'
FEEDBACK_DB_PATH = 'db/nextest_feedback.db'
OUTPUT_DIR = 'generated'
FTEST_DIR = 'ftests'
STATIC_DIR = 'static'
REPORTS_DIR = 'reports'
DOMAIN = 'doip'
DASHBOARD_HTML = 'nextest_dashboard.html'
REPORT_PATH = None
 
# ── Terminal helpers (same as v4) 
def _c(col, t):
    m = {'g':'\033[92m','a':'\033[93m','r':'\033[91m',
         'b':'\033[94m','cy':'\033[96m','e':'\033[90m','bold':'\033[1m'}
    return m.get(col,'') + str(t) + '\033[0m'
 
def _ts(): return _c('e', time.strftime('%H:%M:%S'))
def ok(m): print(f" {_ts()} {_c('g','[OK ]')} {m}")
def info(m):print(f" {_ts()} {_c('b','[-- ]')} {m}")
def warn(m):print(f" {_ts()} {_c('a','[!! ]')} {m}")
def err(m): print(f" {_ts()} {_c('r','[ERR]')} {m}")
 
def banner():
    print()
    print(_c('cy',' ╔════════════════════════════════════════════════════╗'))
    print(_c('cy',' ║') + _c('bold',f' NexTest v{VERSION} — Full Test Intelligence Pipeline ') + _c('cy','║'))
    print(_c('cy',' ║') + _c('e',' Layer1:Hash → Layer2:FAISS → Layer3:LLM ') + _c('cy','║'))
    print(_c('cy',' ║') + _c('e',' Phase2: Techniques·Risk·Stories·Checklist ') + _c('cy','║'))
    print(_c('cy',' ╚════════════════════════════════════════════════════╝'))
    print()
 
def _try_import(module_name):
    try:
        return importlib.import_module(module_name)
    except ImportError:
        return None
 
# PHASE 2 RUNNERS (each uses the exact API confirmed from the module files)
 
# nextest_analyzer API:
# extract_functions(source_text) -> list NOTE: takes TEXT not filepath
# analyse(fn, domain) -> dict
 
def _p1_enrich(fns, asil_override=None):
    """Return enriched list using nextest_analyzer.analyse()"""
    enriched = []
    for fn in fns:
        en = analyse(fn, DOMAIN)
        if asil_override:
            en['asil'] = asil_override
        enriched.append(en)
    return enriched
 
# TechniqueEngine (nextest_techniques):
# eng = TechniqueEngine()
# eng.analyse(fn, enriched) — call per function
# eng.save_report(path)
# eng.results — list (property, NOT callable)
 
def _run_techniques(fns, enriched, rd):
    mod = _try_import('nextest_techniques')
    if not mod:
        warn(' [SKIP] nextest_techniques not available')
        return {}
    info(' [techniques] EP / BVA / Decision Table / State Transition...')
    eng = mod.TechniqueEngine()
    for fn, en in zip(fns, enriched):
        try:
            eng.analyse(fn, en)
        except Exception as e:
            warn(f' techniques.analyse({fn.get("name","?")}) error: {e}')
    path = os.path.join(rd, 'techniques_report.json')
    try:
        eng.save_report(path)
    except Exception as e:
        warn(f' techniques.save_report error: {e}')
    results = eng.results if isinstance(eng.results, list) else eng.results()
    total = len(results)
    ok(f' [techniques] {total} analyses → {path}')
    return {'summary': {'total_tests': total}, 'results': results}
 
# nextest_coverage has the same TechniqueEngine class
 
def _run_coverage(fns, enriched, rd):
    mod = _try_import('nextest_coverage')
    if not mod:
        warn(' [SKIP] nextest_coverage not available')
        return {}
    info(' [coverage] Statement / Branch / MC-DC...')
    eng = mod.TechniqueEngine()
    for fn, en in zip(fns, enriched):
        try:
            eng.analyse(fn, en)
        except Exception as e:
            warn(f' coverage.analyse({fn.get("name","?")}) error: {e}')
    path = os.path.join(rd, 'coverage_report.json')
    try:
        eng.save_report(path)
    except Exception as e:
        warn(f' coverage.save_report error: {e}')
    results = eng.results if isinstance(eng.results, list) else eng.results()
    ok(f' [coverage] {len(results)} analyses → {path}')
    return {'summary': {'branch_pct': 'see report'}, 'results': results}
 
# DefectLog (nextest_defect):
# dl = DefectLog(db_path)
# dl.metrics() -> dict
# dl.report_card(total_functions) -> dict
# dl.close()
 
def _run_defect(rd, nextest_dir, fns):
    mod = _try_import('nextest_defect')
    if not mod:
        warn(' [SKIP] nextest_defect not available')
        return {}
    info(' [defect] ISO/IEC/IEEE 29119-3 anomaly log...')
    db_path = os.path.join(nextest_dir, 'db', 'nextest_feedback.db')
    try:
        dl = mod.DefectLog(db_path)
        metrics = dl.metrics()
        card = dl.report_card(total_functions=len(fns))
        dl.close()
    except Exception as e:
        warn(f' defect error: {e}')
        return {}
    report = {'summary': {'total_defects': metrics.get('total', 0)},
              'metrics': metrics, 'report_card': card}
    path = os.path.join(rd, 'defect_report.json')
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, 'w', encoding='utf-8') as f:
        json.dump(report, f, indent=2)
    ok(f' [defect] {metrics.get("total",0)} defects → {path}')
    return report
 
# RiskRegister (nextest_risk):
# rr = RiskRegister(db_path)
# rr.seed_defaults() -> int
# rr.metrics() -> dict
# rr.heatmap_data() -> list
# rr.report_card() -> dict
# rr.close()
 
def _run_risk(fns, enriched, rd, nextest_dir):
    mod = _try_import('nextest_risk')
    if not mod:
        warn(' [SKIP] nextest_risk not available')
        return {}
    info(' [risk] ISO 31000 risk register...')
    db_path = os.path.join(nextest_dir, 'db', 'nextest_feedback.db')
    try:
        rr = mod.RiskRegister(db_path)
        rr.seed_defaults()
        metrics = rr.metrics()
        heatmap = rr.heatmap_data()
        card = rr.report_card()
        rr.close()
    except Exception as e:
        warn(f' risk error: {e}')
        return {}
    total = metrics.get('total', 0)
    critical = metrics.get('by_level', {}).get('CRITICAL', 0)
    report = {'summary': {'total_risks': total, 'critical': critical},
              'metrics': metrics, 'heatmap': heatmap, 'report_card': card}
    path = os.path.join(rd, 'risk_report.json')
    with open(path, 'w', encoding='utf-8') as f:
        json.dump(report, f, indent=2)
    ok(f' [risk] {total} risks ({critical} critical) → {path}')
    return report
 
# Monitor (nextest_monitor):
# m = Monitor(reports_dir, db_path)
# m.build_report() -> dict
# m.save(report, path)
# m.close()
 
def _run_monitor(rd, nextest_dir):
    mod = _try_import('nextest_monitor')
 
    if not mod:
        warn(' [SKIP] nextest_monitor not available')
        return {}
 
    info(' [monitor] 29119-3 test monitoring & control...')
 
    db_path = os.path.join(
        nextest_dir,
        'db',
        'nextest_feedback.db'
    )
 
    try:
        #
        # Support multiple Monitor constructor signatures
        #
        try:
            m = mod.Monitor(
                reports_dir=rd,
                db_path=db_path
            )
 
        except TypeError:
            try:
                m = mod.Monitor(
                    rd,
                    db_path
                )
 
            except TypeError:
                m = mod.Monitor(
                    db_path
                )
 
        rpt = m.build_report()
 
        path = os.path.join(
            rd,
            'monitor_report.json'
        )
 
        m.save(
            rpt,
            path
        )
 
        if hasattr(m, 'close'):
            m.close()
 
    except Exception as e:
        warn(f' monitor error: {e}')
        return {}
 
    ok(f' [monitor] → {path}')
 
    return rpt
 
# Planner (nextest_plan):
# p = Planner(gen_report)
# p.load()
# p.build_report() -> dict
# p.save(report, path)
 
def _run_plan(rd, nextest_dir, sprint_days):
    mod = _try_import('nextest_plan')
    if not mod:
        warn(' [SKIP] nextest_plan not available')
        return {}
    info(f' [plan] Sprint planning ({sprint_days}-day sprints)...')
    gen_report = os.path.join(nextest_dir, OUTPUT_DIR, 'generation_report.json')
    try:
        p = mod.Planner(gen_report=gen_report)
        p.load()
        rpt = p.build_report()
        path = os.path.join(rd, 'plan_report.json')
        p.save(rpt, path)
    except Exception as e:
        warn(f' plan error: {e}')
        return {}
    s = rpt.get('summary', {})
    ok(f' [plan] {s.get("sprints","?")} sprints → {path}')
    return rpt
 
# ChecklistEngine (nextest_checklist):
# ce = ChecklistEngine()
# ce.build_report(fns, enriched_list) -> dict
# ce.save(report, path)
 
def _run_checklist(fns, enriched, rd):
    mod = _try_import('nextest_checklist')
    if not mod:
        warn(' [SKIP] nextest_checklist not available')
        return {}
    info(' [checklist] DoIP / AUTOSAR / ISO 26262 checklists...')
    try:
        ce = mod.ChecklistEngine()
        rpt = ce.build_report(fns, enriched)
        chk = os.path.join(rd, 'checklists')
        os.makedirs(chk, exist_ok=True)
        path = os.path.join(chk, 'checklist_report.json')
        ce.save(rpt, path)
    except Exception as e:
        warn(f' checklist error: {e}')
        return {}
    s = rpt.get('summary', {})
    ok(f' [checklist] {s.get("total_checklist_items","?")} items → {path}')
    return rpt

STORE_THRESHOLD = 75
 
# StoriesEngine (nextest_stories):
# se = StoriesEngine()
# se.build_report(fns, enriched_list) -> dict
# se.save(report, output_dir) -> list[str]
 
def _run_stories(fns, enriched, rd):
    mod = _try_import('nextest_stories')
    if not mod:
        warn(' [SKIP] nextest_stories not available')
        return {}
    info(' [stories] User stories & Gherkin .feature files...')
    try:
        se = mod.StoriesEngine()
        rpt = se.build_report(fns, enriched)
        saved = se.save(rpt, os.path.join(rd, 'stories'))
    except Exception as e:
        warn(f' stories error: {e}')
        return {}
    s = rpt.get('summary', {})
    ok(f' [stories] {s.get("total_stories","?")} stories, {s.get("total_story_points","?")} pts')
    return rpt
 
def _run_phase2(fns, enriched, nextest_dir, only=None):
    """Run all Phase 2 modules. `only` = single module name or None for all."""
    rd = os.path.join(nextest_dir, REPORTS_DIR)
    os.makedirs(rd, exist_ok=True)
 
    def run(name):
        return only is None or only == 'all' or only == name
 
    reports = {}
    print()
    info('─' * 56)
    info('Phase 2 modules:')
    if run('techniques'): reports['techniques'] = _run_techniques(fns, enriched, rd)
    if run('coverage'): reports['coverage'] = _run_coverage(fns, enriched, rd)
    if run('defect'): reports['defect'] = _run_defect(rd, nextest_dir, fns)
    if run('risk'): reports['risk'] = _run_risk(fns, enriched, rd, nextest_dir)
    if run('monitor'): reports['monitor'] = _run_monitor(rd, nextest_dir)
    if run('plan'): reports['plan'] = _run_plan(rd, nextest_dir, 10)
    if run('checklist'): reports['checklist'] = _run_checklist(fns, enriched, rd)
    if run('stories'): reports['stories'] = _run_stories(fns, enriched, rd)
    info('─' * 56)
 
    summary = {
        'meta': {
            'timestamp': datetime.utcnow().isoformat() + 'Z',
            'version': f'NexTest v{VERSION}',
            'functions': len(fns),
        },
        'counts': {
            'technique_analyses': reports.get('techniques', {}).get('summary', {}).get('total_tests', 0),
            'risks': reports.get('risk', {}).get('summary', {}).get('total_risks', 0),
            'critical_risks': reports.get('risk', {}).get('summary', {}).get('critical', 0),
            'defects': reports.get('defect', {}).get('summary', {}).get('total_defects', 0),
            'checklist_items': reports.get('checklist', {}).get('summary', {}).get('total_checklist_items', 0),
            'stories': reports.get('stories', {}).get('summary', {}).get('total_stories', 0),
        },
    }
    logs_dir = os.path.join(nextest_dir, 'logs')
    os.makedirs(logs_dir, exist_ok=True)
    with open(os.path.join(logs_dir, 'nextest_phase2_summary.json'), 'w') as f:
        json.dump(summary, f, indent=2)
 
    print()
    print(_c('cy', f' ┌── Phase 2 Summary ──────────────────────────────────┐'))
    print(_c('cy', f' │') + f' {len(fns)} functions | NexTest v{VERSION}' + ' ' * 28 + _c('cy', '│'))
    print(_c('cy', f' │') + f' Technique analyses : {summary["counts"]["technique_analyses"]}' + ' ' * 35 + _c('cy', '│'))
    print(_c('cy', f' │') + f' Risks (total/crit) : {summary["counts"]["risks"]} / {summary["counts"]["critical_risks"]}' + ' ' * 33 + _c('cy', '│'))
    print(_c('cy', f' │') + f' Defects logged : {summary["counts"]["defects"]}' + ' ' * 35 + _c('cy', '│'))
    print(_c('cy', f' │') + f' Checklist items : {summary["counts"]["checklist_items"]}' + ' ' * 35 + _c('cy', '│'))
    print(_c('cy', f' │') + f' User stories : {summary["counts"]["stories"]}' + ' ' * 35 + _c('cy', '│'))
    print(_c('cy', f' │') + f' Reports folder : {os.path.abspath(rd)}' + _c('cy', '│'))
    print(_c('cy', f' └─────────────────────────────────────────────────────┘'))
    return reports
 
# process_file
 
def process_file(fpath: pathlib.Path, db: NexTestDB,
                  available_models: list,
                  regression_tracker=None,
                  run_id: str = '') -> dict:
    info(f'Processing: {fpath.name}')
    source = fpath.read_text(errors='replace')
    fns = extract_functions(source)
 
    if not fns:
        warn(f' No testable functions found in {fpath.name}')
        return {}
 
    info(f' Found {len(fns)} functions')
 
    static_mod = _try_import('nextest_static')
    static_results = {}
    if static_mod:
        try:
            static_report = static_mod.analyse_file(str(fpath), fns)
            static_mod.save_report(static_report, STATIC_DIR)
            static_results = {r['name']: r for r in static_report.get('functions', [])}
            info(f' Static: quality={static_report["summary"]["quality_score"]} '
                 f'HIGH_flags={static_report["flag_severity"].get("HIGH",0)}')
        except Exception as e:
            warn(f' Static analysis error: {e}')
 
    classifier_mod = _try_import('nextest_classifier')
    ftest_mod = _try_import('nextest_ftest_gen')
 
    stats = {
        'total': len(fns), 'exact': 0, 'pattern': 0,
        'llm_fast': 0, 'llm_primary': 0, 'llm_deep': 0,
        'failed': 0, 'time_saved_sec': 0, 'functions': []
    }
    all_tests = []
    t_start = time.time()
 
    try:
        from nextest_router import MODEL_FAST, MODEL_DEEP
    except ImportError:
        MODEL_FAST = MODEL_DEEP = ''
 
    for fn in fns:
        fn_start = time.time()
        enriched = analyse(fn, DOMAIN)
        complexity = enriched['complexity']
        asil = enriched['asil']
        coverage = enriched['coverage_tags']
        fn['source_file'] = str(fpath)
 
        info(f" {fn['name']:<40} [complexity={complexity} ASIL={asil}]")
 
        if regression_tracker and run_id:
            try:
                norm = normalise_body(fn.get('body', ''))
                regression_tracker.snapshot(run_id, fn, norm, complexity, asil)
            except Exception:
                pass
 
        classification = {}
        if classifier_mod:
            try:
                classification = classifier_mod.classify(fn, enriched)
            except Exception:
                pass
 
        st = static_results.get(fn['name'], {})
        fn_record = {
            'name': fn['name'], 'ret_type': fn.get('ret_type', ''),
            'complexity': complexity, 'asil': asil, 'coverage': coverage,
            'match_type': '', 'cosine': 0.0, 'model': '', 'status': 'PASS', 'elapsed': 0.0,
            'source_fn': '',
            'test_level': classification.get('test_level', 'Component'),
            'test_type': classification.get('test_type', 'Functional'),
            'technique': classification.get('technique', []),
            'box_type': classification.get('box_type', 'Black-Box'),
            'loc': st.get('loc', 0),
            'halstead_effort': st.get('halstead', {}).get('effort', 0),
            'static_flags': [f['code'] for f in st.get('flags', [])],
            'fan_out': st.get('fan_out', 0),
        }
 
        result = db.lookup(fn)

        if result.hit:

            if result.match_type == 'exact':
                ok(f' Cache EXACT ← {result.source_fn}')
                stats['exact'] += 1
                stats['time_saved_sec'] += 50

                fn_record['match_type'] = 'EXACT'
                fn_record['cosine'] = 1.0

            else:
                ok(
                    f' Cache PATTERN ← {result.source_fn} '
                    f'(cosine={result.score:.2f})'
                )

                if result.adapted:
                    info(
                        f' (name adapted: '
                        f'{result.source_fn} → {fn["name"]})'
                    )

                stats['pattern'] += 1
                stats['time_saved_sec'] += 35

                fn_record['match_type'] = 'PATTERN'
                fn_record['cosine'] = round(result.score, 3)

            fn_record['model'] = result.model_used or 'cache'
            fn_record['source_fn'] = result.source_fn or fn['name']

            test_code = result.test_code

        else:

            if not available_models:
                warn(f' No Ollama models — skipping {fn["name"]}')

                stats['failed'] += 1

                fn_record['status'] = 'FAIL'
                fn_record['match_type'] = 'MISS'

                stats['functions'].append(fn_record)

                continue

            model = route_model(
                fn,
                available_models
            )

            near_miss = ''

            if result.best_miss_score > 0.60:

                try:
                    candidates = db._faiss.search(
                        db._embed(
                            normalise_body(fn['body'])
                        ),
                        top_k=1
                    )

                    if candidates:

                        match_hash, _ = candidates[0]

                        row = db._conn.execute(
                            """
                            SELECT test_code
                            FROM functions
                            WHERE fn_hash=?
                            """,
                            (match_hash,)
                        ).fetchone()

                        if row:
                            near_miss = row[0]

                except Exception:
                    pass

            test_code = call_ollama(
                fn,
                model,
                near_miss_context=near_miss
            )

            if not test_code:

                warn(f' FAILED: {fn["name"]}')

                stats['failed'] += 1

                fn_record['status'] = 'FAIL'
                fn_record['match_type'] = 'MISS'
                fn_record['model'] = model

                stats['functions'].append(fn_record)

                continue

            #
            # First validation pass
            #
            passed, reason = validate(
                test_code,
                fn,
                str(fpath)
            )

            #
            # Retry once if validation fails
            #
            if not passed:

                warn(
                    f' Validation failed ({reason}) '
                    f'— retrying once'
                )

                test_code = call_ollama(
                    fn,
                    model
                )

                if test_code:

                    passed, reason = validate(
                        test_code,
                        fn,
                        str(fpath)
                    )

            #
            # Reject invalid generations
            #
            if not passed:

                warn(
                    f'Rejected invalid generation: {fn["name"]}'
                )

                stats['failed'] += 1

                fn_record['status'] = 'FAIL'

                stats['functions'].append(fn_record)

                continue

            #
            # Score valid generations
            #
            quality_score = score_generated_test(
                test_code,
                fn
            )

            fn_record['quality_score'] = quality_score

            #STORE_THRESHOLD = 75

            if quality_score >= STORE_THRESHOLD:

                db.store(
                    fn,
                    test_code,
                    model=model,
                    source='local_llm',
                    asil=asil,
                    coverage_tags=coverage
                )

                fn_record['db_stored'] = True

                ok(
                    f' Generated via {model} '
                    f'+ stored in DB '
                    f'(score={quality_score})'
                )

            else:

                fn_record['db_stored'] = False

                warn(
                    f' Generated via {model} '
                    f'but NOT stored '
                    f'(score={quality_score})'
                )

            fn_record['match_type'] = 'LLM'
            fn_record['model'] = model

            fn_record['cosine'] = round(
                result.best_miss_score,
                3
            )

            if model == MODEL_FAST:
                stats['llm_fast'] += 1
            elif model == MODEL_DEEP:
                stats['llm_deep'] += 1
            else:
                stats['llm_primary'] += 1
 
        elapsed = time.time() - fn_start
        fn_record['elapsed'] = round(elapsed, 1)
        stats['functions'].append(fn_record)
 
        if ftest_mod and asil in ('B', 'C', 'D'):
            try:
                ftest_mod.generate_integration_stub(fn, enriched, FTEST_DIR)
            except Exception:
                pass
 
        match_label = result.match_type if result.hit else model
        all_tests.append(
            f'\n// ── {fn["name"]:<40} '
            f'[ASIL={asil} cx={complexity} src={match_label}] [{elapsed:.1f}s]\n'
            f'{test_code}\n'
        )
 
    if not all_tests:
        return stats
 
    os.makedirs(OUTPUT_DIR, exist_ok=True)
    out_path = os.path.join(OUTPUT_DIR, fpath.stem + '_generated_tests.cpp')
    total_elapsed = time.time() - t_start
    llm_total = stats['llm_fast'] + stats['llm_primary'] + stats['llm_deep']
    header = (
        f'// NexTest v{VERSION} — Auto-generated\n'
        f'// Source: {fpath.name}\n'
        f'// Generated: {time.strftime("%Y-%m-%d %H:%M:%S")}\n'
        f'// Functions: {len(fns)} total | '
        f'Exact:{stats["exact"]} Pattern:{stats["pattern"]} '
        f'LLM:{llm_total} Failed:{stats["failed"]}\n'
        f'// Time: {total_elapsed:.0f}s | '
        f'~{stats["time_saved_sec"]//60}min saved\n'
        f'// {"="*60}\n'
        f'#include "{fpath.name}"\n\n'
    )
    pathlib.Path(out_path).write_text(header + '\n'.join(all_tests), encoding='utf-8')
    ok(f' Written → {out_path}')
    return stats
 
# MAIN
 
def main():
    banner()
    ap = argparse.ArgumentParser(description=f'NexTest v{VERSION} — Full Test Intelligence Pipeline')
    ap.add_argument('--input', help='C++ file or directory')
 
    ap.add_argument(
        '--output-dir',
        default=None,
        help='Output folder for generated reports'
    )
 
    ap.add_argument('--recursive', action='store_true')
    ap.add_argument('--db', default=DB_PATH)
    ap.add_argument('--asil', default=None, choices=['A','B','C','D'],
                     help='Override ASIL for all functions')
    ap.add_argument('--sprint-days', default=10, type=int, metavar='N')
    ap.add_argument('--stats', action='store_true')
    ap.add_argument('--no-dashboard', action='store_true')
    ap.add_argument('--feedback', action='store_true')
    ap.add_argument('--regression', action='store_true')
    ap.add_argument('--report', action='store_true')
    ap.add_argument('--no-static', action='store_true')
    ap.add_argument('--no-reports', action='store_true')
    ap.add_argument('--no-phase2', action='store_true',
                     help='Skip Phase 2 modules (run v4 pipeline only)')
    ap.add_argument('--phase2-only', action='store_true',
                     help='Skip v4 LLM pipeline; run Phase 2 analysis only')
    ap.add_argument('--module', default=None,
                     choices=['techniques','coverage','defect','risk',
                              'monitor','plan','checklist','stories','all'],
                     help='Run only this Phase 2 module')
    ap.add_argument('--list-functions',action='store_true',
                     help='Print extracted functions and exit')
    ap.add_argument('--open-dashboard',action='store_true',
                     help='Open dashboard after run')
    ap.add_argument('--include', nargs='*', default=[])
    ap.add_argument('-v','--verbose', action='store_true')
    args = ap.parse_args()
 
    global OUTPUT_DIR, STATIC_DIR, REPORTS_DIR, REPORT_PATH
 
    if args.output_dir:
        OUTPUT_DIR = os.path.join(args.output_dir, 'generated')
        STATIC_DIR = os.path.join(args.output_dir, 'static')
        REPORTS_DIR = os.path.join(args.output_dir, 'reports')
 
    os.makedirs(OUTPUT_DIR, exist_ok=True)
    os.makedirs(STATIC_DIR, exist_ok=True)
    os.makedirs(REPORTS_DIR, exist_ok=True)
 
    REPORT_PATH = os.path.join(
        OUTPUT_DIR,
        'generation_report.json'
    )
 
    # Work out nextest_dir (where this script lives)
    nextest_dir = os.path.dirname(os.path.abspath(__file__))
 
    # --regression
    if args.regression:
        if not pathlib.Path(args.db).exists():
            err(f'DB not found: {args.db}'); return
        db = NexTestDB(args.db)
        reg = _try_import('nextest_regression')
        if reg:
            try:
                rt = reg.RegressionTracker(FEEDBACK_DB_PATH)
                candidates = rt.open_candidates()
                summary = rt.regression_summary()
                print(f'\nRegression candidates: {summary["open"]} open / {summary["total"]} total')
                for c in candidates[:20]:
                    print(f' [{c["change_type"]:8}] {c["fn_name"]:40} {c["source_file"]}')
                rt.close()
            except Exception as e:
                warn(f'Regression error: {e}')
        else:
            warn('nextest_regression.py not available')
        db.close(); return
 
    # --feedback
    if args.feedback:
        fb_mod = _try_import('nextest_feedback')
        if fb_mod:
            fb = fb_mod.FeedbackStore(FEEDBACK_DB_PATH)
            agg = fb.aggregated()
            print(json.dumps(agg, indent=2))
            fb.close()
        else:
            warn('nextest_feedback.py not available')
        return
 
    # --report only
    if args.report:
        _build_reports()
        _open_dashboard(args.no_dashboard)
        return
 
    # --stats
    if args.stats:
        if pathlib.Path(args.db).exists():
            db = NexTestDB(args.db)
            s = db.stats()
            info(f"DB: {s['total']} entries | FAISS: {s['faiss_vectors']} vectors")
            _write_report({}, s, args.db)
            db.close()
        _build_reports()
        _open_dashboard(args.no_dashboard)
        return
 
    if not args.input:
        ap.print_help(); return
 
    # Resolve files
    p = pathlib.Path(args.input)
    if p.is_file():
        files = [p]
    elif args.recursive:
        files = list(p.rglob('*.cpp')) + list(p.rglob('*.hpp'))
    else:
        files = list(p.glob('*.cpp')) + list(p.glob('*.hpp'))
    if not files and p.is_file():
        files = [p]
 
    if not files:
        # Maybe they passed a single file path that glob didn't find
        if p.exists():
            files = [p]
        else:
            err(f'No .cpp/.hpp files found at: {args.input}')
            return
 
    # --list-functions
    if args.list_functions:
        for fpath in files:
            source = fpath.read_text(errors='replace')
            fns = extract_functions(source)
            enriched = _p1_enrich(fns, args.asil)
            print(f'\n{fpath.name}: {len(fns)} functions')
            print(f' {"#":>4} {"Function":<50} {"ASIL":>5} {"Cx":>4}')
            print(' ' + '-' * 68)
            for i, (fn, en) in enumerate(zip(fns, enriched), 1):
                print(f' {i:>4} {fn.get("name","?"):<50} {en.get("asil","?"):>5} {en.get("complexity",1):>4}')
        return
 
    #fixes.....
    if args.phase2_only:
        for fpath in files:
            source = fpath.read_text(errors='replace')
            fns = extract_functions(source)
            enriched = _p1_enrich(fns, args.asil)
            info(f'{fpath.name}: {len(fns)} functions extracted')
            _run_phase2(fns, enriched, nextest_dir, only=args.module)
        _open_dashboard(not args.open_dashboard and args.no_dashboard)
        return
 
    # piepline 1
    if not pathlib.Path(args.db).exists():
        err(f'Database not found: {args.db}')
        err('Run seeder.py first.')
        # Fall through to phase2 only if --no-phase2 not set
        if not args.no_phase2:
            warn('Falling back to Phase 2 analysis only (no DB/LLM)')
            for fpath in files:
                source = fpath.read_text(errors='replace')
                fns = extract_functions(source)
                enriched = _p1_enrich(fns, args.asil)
                _run_phase2(fns, enriched, nextest_dir, only=args.module)
            _open_dashboard(not args.open_dashboard and args.no_dashboard)
        return
 
    db = NexTestDB(args.db)
    s = db.stats()
    info(f"DB: {s['total']} entries | FAISS: {s['faiss_vectors']} vectors | "
         f"avg complexity: {s['avg_complexity']}")
 
    reg_mod = _try_import('nextest_regression')
    regression_tracker = None
    if reg_mod:
        try:
            regression_tracker = reg_mod.RegressionTracker(FEEDBACK_DB_PATH)
        except Exception as e:
            warn(f'Regression tracker unavailable: {e}')
 
    available = check_ollama()
    if not available:
        warn('Ollama not running. Cache hits still work.')
    else:
        info(f'Ollama models: {available}')
 
    totals = {k: 0 for k in
              ['total','exact','pattern','llm_fast','llm_primary','llm_deep',
               'failed','time_saved_sec']}
    all_functions = []
    all_fns_enriched = []  # collect for phase 2
 
    for fpath in files:
        run_id = ''
        if regression_tracker:
            try:
                run_id = regression_tracker.new_run(str(fpath))
            except Exception:
                pass
 
        file_stats = process_file(fpath, db, available, regression_tracker, run_id)
 
        if regression_tracker and run_id:
            try:
                diff = regression_tracker.diff_with_previous(run_id, str(fpath))
                if not diff.get('first_run'):
                    added = len(diff.get('added', []))
                    modified = len(diff.get('modified', []))
                    deleted = len(diff.get('deleted', []))
                    if added or modified or deleted:
                        warn(f' Regression: +{added} added ~{modified} modified -{deleted} deleted')
                    regression_tracker.update_run(
                        run_id,
                        file_stats.get('total', 0),
                        (file_stats.get('exact',0) + file_stats.get('pattern',0))
                        / max(file_stats.get('total',1), 1) * 100
                    )
            except Exception:
                pass
 
        for k in totals:
            totals[k] += file_stats.get(k, 0)
        all_functions.extend(file_stats.get('functions', []))
 
        # Collect fns+enriched for Phase 2
        source = fpath.read_text(errors='replace')
        fns_raw = extract_functions(source)
        enriched = _p1_enrich(fns_raw, args.asil)
        all_fns_enriched.append((fns_raw, enriched))
 
    print()
    total = totals['total']
    hits = totals['exact'] + totals['pattern']
    hit_rate = (hits / total * 100) if total else 0
    llm_tot = totals['llm_fast'] + totals['llm_primary'] + totals['llm_deep']
    ok(f'Done: {total} functions | hit rate: {hit_rate:.0f}% '
       f'({totals["exact"]} exact + {totals["pattern"]} pattern)')
    ok(f'LLM calls: {llm_tot} | Failed: {totals["failed"]} | '
       f'~{totals["time_saved_sec"]//60} min saved')
 
    # ── LIVE EXECUTION DASHBOARD: write live_status.json for THIS run ────────
    fname_display = files[0].name if len(files) == 1 else f'{len(files)} files'
    _write_live_status(fname_display, totals, hit_rate, s)
 
    runner_mod = _try_import('nextest_runner')
    runner_report = {}
    if runner_mod:
        try:
            runner_report = runner_mod.run_all(OUTPUT_DIR, args.include)
        except Exception as e:
            warn(f'Runner error: {e}')
 
    _write_report(
        {'totals': totals, 'functions': all_functions,
         'hit_rate_pct': round(hit_rate, 1), 'runner': runner_report},
        s, args.db
    )
 
    if not args.no_reports:
        _build_reports()
 
    if regression_tracker:
        try:
            reg_sum = regression_tracker.regression_summary()
            if reg_sum['open'] > 0:
                warn(f'Open regression candidates: {reg_sum["open"]} (run --regression to list)')
            regression_tracker.close()
        except Exception:
            pass
 
    # (new fixes....)
    if not args.no_phase2 and all_fns_enriched:
        # Merge all files' functions together
        all_fns = [fn for fns, _ in all_fns_enriched for fn in fns]
        all_enr = [en for _, enr in all_fns_enriched for en in enr]
        _run_phase2(all_fns, all_enr, nextest_dir, only=args.module)
 
    if args.open_dashboard or not args.no_dashboard:
        _open_dashboard(args.no_dashboard and not args.open_dashboard)
    db.close()
 
# Report helpers
 
def _write_live_status(fname, totals, hit_rate, db_stats, reports_dir=REPORTS_DIR):
    """Write reports/live_status.json for the CURRENT run only.
    Reuses values already computed in main() — no recalculation."""
    os.makedirs(reports_dir, exist_ok=True)
    live = {
        "file": fname,
        "timestamp": time.strftime('%Y-%m-%d %H:%M:%S'),
        "functions": totals.get('total', 0),
        "exact_hits": totals.get('exact', 0),
        "pattern_hits": totals.get('pattern', 0),
        "llm_calls": totals.get('llm_fast', 0) + totals.get('llm_primary', 0) + totals.get('llm_deep', 0),
        "failed": totals.get('failed', 0),
        "hit_rate_pct": round(hit_rate, 0),
        "time_saved_min": totals.get('time_saved_sec', 0) // 60,
        "db_entries": db_stats.get('total', 0),
        "faiss_vectors": db_stats.get('faiss_vectors', 0),
    }
    path = os.path.join(reports_dir, 'live_status.json')
    with open(path, 'w', encoding='utf-8') as f:
        json.dump(live, f, indent=2)
    ok(f' [live] → {path}')
    return live
 
def _build_reports():
    report_mod = _try_import('nextest_report')
    if report_mod:
        try:
            rb = report_mod.ReportBuilder(REPORT_PATH, f'{STATIC_DIR}/static_report.json')
            paths = rb.build_all(REPORTS_DIR)
            for k, v in paths.items():
                info(f'Report [{k}] → {v}')
        except Exception as e:
            warn(f'Report builder error: {e}')
 
def _write_report(run_data: dict, db_stats: dict, db_path: str):
    os.makedirs(OUTPUT_DIR, exist_ok=True)
    totals = run_data.get('totals', {})
    functions = run_data.get('functions', [])
    runner = run_data.get('runner', {})
    report = {
        'meta': {'timestamp': time.strftime('%Y-%m-%d %H:%M:%S'),
                 'db_path': db_path, 'version': f'NexTest v{VERSION}'},
        'summary': {
            'total': totals.get('total', 0), 'exact': totals.get('exact', 0),
            'pattern': totals.get('pattern', 0),
            'llm_fast': totals.get('llm_fast', 0),
            'llm_primary': totals.get('llm_primary', 0),
            'llm_deep': totals.get('llm_deep', 0),
            'failed': totals.get('failed', 0),
            'time_saved_sec': totals.get('time_saved_sec', 0),
            'hit_rate_pct': run_data.get('hit_rate_pct', 0),
        },
        'db': {
            'total': db_stats.get('total', 0),
            'faiss_vectors': db_stats.get('faiss_vectors', 0),
            'avg_complexity': db_stats.get('avg_complexity', 0),
            'max_complexity': db_stats.get('max_complexity', 0),
            'by_model': db_stats.get('by_model', {}),
            'by_asil': db_stats.get('by_asil', {}),
        },
        'runner': {
            'total_tests': runner.get('total_tests', 0),
            'assert_count': runner.get('assert_count', 0),
            'boundary_tests': runner.get('boundary_tests', 0),
            'fault_tests': runner.get('fault_tests', 0),
            'estimated_branch_coverage': runner.get('estimated_branch_coverage', 0),
            'compile_pass_rate': runner.get('compile_pass_rate'),
            'coverage_gaps': runner.get('coverage_gaps', [])[:10],
            'pyramid': runner.get('pyramid', {'unit':0,'integration':0,'system':0,'acceptance':0}),
        },
        #added 6th august,2026
        'live_metrics': {
            'db_entries': db_stats.get('total', 0),
            'faiss_vectors': db_stats.get('faiss_vectors', 0),
            'cache_exact': totals.get('exact', 0),
            'cache_pattern': totals.get('pattern', 0),
            'llm_calls':
                totals.get('llm_fast', 0)
                + totals.get('llm_primary', 0)
                + totals.get('llm_deep', 0),
            'functions_processed': totals.get('total', 0),
            'time_saved_minutes': totals.get('time_saved_sec', 0) // 60,
            'hit_rate_pct': run_data.get('hit_rate_pct', 0)
        },
 
        'functions': functions,
        'principles': [
            {'n':'01','title':'Testing shows presence of defects, not absence',
             'desc':'NexTest detects missing guards, invalid token handling and ASIL boundary violations.','status':'Applied'},
            {'n':'02','title':'Exhaustive testing is impossible',
             'desc':'Equivalence partitioning and BVA achieve meaningful coverage with minimal test cases.','status':'Applied'},
            {'n':'03','title':'Early testing saves time and money',
             'desc':'NexTest integrates at source-file parsing stage — before compilation.','status':'Applied'},
            {'n':'04','title':'Defects cluster together',
             'desc':'High-complexity, high-ASIL functions receive P1 scheduling.','status':'Applied'},
            {'n':'05','title':'Beware of the pesticide paradox',
             'desc':'NexTest rotates between exact matches and pattern-adapted tests.','status':'Applied'},
            {'n':'06','title':'Testing is context dependent',
             'desc':'DoIP/SOME-IP automotive context with ISO 26262 ASIL levels.','status':'Applied'},
            {'n':'07','title':'Absence-of-errors fallacy',
             'desc':'ASIL-C/D adequacy requires human review.','status':'Open'},
        ],
        'estimation': {
            'ratio': {'baseline_per_fn_min': 3.0, 'cache_hit_min': 0.1, 'pattern_min': 0.5},
            'pert': {'optimistic': 8, 'most_likely': 12.5, 'pessimistic': 25},
            'delphi': {'est1': 10, 'est2': 15, 'est3': 14, 'consensus': 13},
            'scaling': {'rate_per_fn': 0.38, 'base_fn': 33, 'base_min': 12.5},
        },
        'sprints': [
            {'name':'Sprint 0','desc':'Infra: DB + FAISS + Seeder setup','pct':100,'status':'Done'},
            {'name':'Sprint 1','desc':'ASIL-C/D functions + BVA coverage','pct':100,'status':'Done'},
            {'name':'Sprint 2','desc':'ASIL-B engine/auth + decision tables','pct':100,'status':'Done'},
            {'name':'Sprint 3','desc':'Pattern classify unknowns + regression','pct':70,'status':'In Progress'},
            {'name':'Sprint 4','desc':'Integration + E2E + ATDD scenarios','pct':20,'status':'Planned'},
            {'name':'Sprint 5','desc':'Regulatory sign-off + company-wide release','pct':0,'status':'Backlog'},
        ],
    }
    pathlib.Path(REPORT_PATH).write_text(json.dumps(report, indent=2), encoding='utf-8')
 
def _open_dashboard(skip: bool):
    if skip:
        return
    dashboard = pathlib.Path(DASHBOARD_HTML)
    if not dashboard.exists():
        warn(f'Dashboard not found: {DASHBOARD_HTML}')
        return
    url = dashboard.resolve().as_uri()
    info(f'Opening dashboard → {url}')
    try:
        webbrowser.open(url)
        ok('Dashboard opened in browser')
    except Exception as e:
        warn(f'Could not open browser: {e}')
 
if __name__ == '__main__':
    main()
 
 