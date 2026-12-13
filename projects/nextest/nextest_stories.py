"""
nextest_stories.py — User Story & BDD/Gherkin Test Generation
=============================================================
Generates structured user stories and Gherkin feature files from
C++ function signatures for DoIP/AUTOSAR automotive test suites.

FEATURES:
  USER STORIES:
    - Role/Goal/Benefit format (As a ... I want ... So that ...)
    - Acceptance criteria in SMART format
    - Story point estimation (Fibonacci) based on complexity
    - Epic/Feature grouping by namespace or class

  BDD / GHERKIN:
    - Feature file generation (.feature) per function cluster
    - Given/When/Then scenario templates
    - Scenario Outline + Examples tables for BVA/EP data
    - Background blocks for shared DoIP setup steps
    - Tags: @smoke @regression @asil_b @doip @autosar

  TRACEABILITY:
    - Story → Requirement mapping (SWS_DoIP_xxxxx, ISO 26262-6)
    - Story → Test case ID mapping
    - Stories exportable to JSON (dashboard) and Markdown

Output:
  stories/stories_report.json  — dashboard Stories tab
  stories/features/            — .feature files per cluster

USAGE:
    from nextest_stories import StoriesEngine
    se = StoriesEngine()
    report = se.build_report(all_functions, all_enriched)
    se.save(report, 'stories/')
"""

import json
import os
import re
import time
from typing import Optional


# ─── Role Mapping ─────────────────────────────────────────────────────────────

def _infer_role(fn: dict, enriched: dict) -> str:
    name = fn.get('name', '').lower()
    if any(k in name for k in ('send', 'transmit', 'write')):
        return 'DoIP client transmitter'
    if any(k in name for k in ('recv', 'receive', 'read')):
        return 'DoIP server receiver'
    if any(k in name for k in ('connect', 'bind', 'listen', 'accept')):
        return 'DoIP connection manager'
    if any(k in name for k in ('parse', 'decode', 'deserialise', 'deserialize')):
        return 'protocol parser'
    if any(k in name for k in ('encode', 'build', 'serialize', 'serialise', 'create')):
        return 'message builder'
    if any(k in name for k in ('validate', 'check', 'verify', 'assert')):
        return 'safety validator'
    if any(k in name for k in ('init', 'setup', 'configure', 'reset')):
        return 'system initialiser'
    asil = enriched.get('asil', '')
    if asil in ('C', 'D'):
        return 'safety engineer'
    return 'automotive software engineer'


def _infer_goal(fn: dict) -> str:
    name = fn.get('name', '')
    params = ', '.join(p.get('name', '') for p in fn.get('params', []))
    return f'invoke {name}({params}) with valid and invalid inputs'


def _infer_benefit(fn: dict, enriched: dict) -> str:
    asil = enriched.get('asil', 'unknown')
    name = fn.get('name', '').lower()
    if 'safety' in name or asil in ('C', 'D'):
        return f'ensure ASIL-{asil} functional safety requirements are met'
    if any(k in name for k in ('connect', 'socket', 'bind')):
        return 'guarantee reliable DoIP transport-layer connectivity'
    if any(k in name for k in ('parse', 'decode')):
        return 'validate correct protocol message interpretation'
    return 'confirm correct behaviour under all specified conditions'


# ─── Story Point Estimation ───────────────────────────────────────────────────

_FIBONACCI = [1, 2, 3, 5, 8, 13, 21]

def _estimate_points(enriched: dict) -> int:
    cx   = enriched.get('complexity', 1)
    asil = enriched.get('asil', '')
    pts  = 1
    if cx <= 2:
        pts = 1
    elif cx <= 4:
        pts = 2
    elif cx <= 7:
        pts = 3
    elif cx <= 10:
        pts = 5
    elif cx <= 15:
        pts = 8
    else:
        pts = 13
    if asil in ('C', 'D'):
        pts = min(_FIBONACCI[_FIBONACCI.index(pts) + 1] if pts in _FIBONACCI[:-1] else 21, 21)
    return pts


# ─── Acceptance Criteria ──────────────────────────────────────────────────────

def _acceptance_criteria(fn: dict, enriched: dict) -> list[str]:
    name = fn.get('name', '')
    asil = enriched.get('asil', 'unknown')
    ret  = fn.get('return_type', 'void')
    criteria = []

    criteria.append(f'AC1: {name}() returns expected result for all valid equivalence classes')
    criteria.append(f'AC2: {name}() handles boundary values (min, max, min±1, max±1) without crash')
    criteria.append(f'AC3: {name}() returns defined error code (not undefined behaviour) for invalid inputs')

    if asil in ('B', 'C', 'D'):
        criteria.append(f'AC4: {name}() traced to safety requirement with ASIL-{asil} rationale')
        criteria.append(f'AC5: {name}() achieves required branch coverage per ISO 26262-6 Table 12')

    if any(k in name.lower() for k in ('connect', 'socket', 'bind')):
        criteria.append(f'AC6: No file descriptor leak on any error path of {name}()')

    if any(k in name.lower() for k in ('parse', 'decode', 'receive', 'recv')):
        criteria.append(f'AC7: {name}() rejects malformed DoIP header (wrong magic, payload overflow)')

    if ret != 'void':
        criteria.append(f'AC8: Return value of type `{ret}` documented and caller-checked')

    return criteria


# ─── Requirement References ───────────────────────────────────────────────────

_DOIP_REFS = {
    'connect':  ['SWS_DoIP_00031', 'SWS_DoIP_00051'],
    'send':     ['SWS_DoIP_00041'],
    'recv':     ['SWS_DoIP_00041', 'SWS_DoIP_00015'],
    'parse':    ['SWS_DoIP_00012', 'SWS_DoIP_00013'],
    'validate': ['SWS_DoIP_00012'],
    'build':    ['SWS_DoIP_00013'],
    'vehicle':  ['SWS_DoIP_00021'],
}

def _req_refs(fn: dict, enriched: dict) -> list[str]:
    name = fn.get('name', '').lower()
    refs = []
    for kw, codes in _DOIP_REFS.items():
        if kw in name:
            refs.extend(codes)
    asil = enriched.get('asil', '')
    if asil in ('B', 'C', 'D'):
        refs.append(f'ISO 26262-6 §8.4 (ASIL-{asil})')
    return list(dict.fromkeys(refs))  # deduplicate, preserve order


# ─── Gherkin Generator ────────────────────────────────────────────────────────

_DOIP_BACKGROUND = """\
  Background:
    Given a DoIP server is running on host "127.0.0.1" port 13400
    And a valid routing activation has been performed
    And all sockets are in a clean state
"""

def _tags(fn: dict, enriched: dict) -> str:
    tags = ['@regression']
    asil = enriched.get('asil', 'unknown')
    name = fn.get('name', '').lower()
    if asil in ('C', 'D'):
        tags.append(f'@asil_{asil.lower()}')
    if 'doip' in name or any(k in name for k in ('connect', 'send', 'recv', 'socket')):
        tags.append('@doip')
    if enriched.get('complexity', 1) <= 3:
        tags.append('@smoke')
    tags.append('@autosar')
    return ' '.join(tags)


def _happy_path_scenario(fn: dict, enriched: dict) -> str:
    name  = fn.get('name', '')
    params = fn.get('params', [])
    param_str = ', '.join(p.get('name', f'param{i}') for i, p in enumerate(params))
    return f"""\
  Scenario: Happy path — {name} succeeds with valid inputs
    Given {name} is called with valid parameters ({param_str or 'no params'})
    When the function executes without error
    Then the return value indicates success
    And no resources are leaked
"""


def _error_scenario(fn: dict, enriched: dict) -> str:
    name = fn.get('name', '')
    return f"""\
  Scenario: Error path — {name} handles invalid input gracefully
    Given {name} is called with a null or out-of-range parameter
    When the function detects the invalid input
    Then it returns a defined error code
    And it does not crash or invoke undefined behaviour
    And any allocated resources are released
"""


def _bva_outline(fn: dict, enriched: dict) -> str:
    name   = fn.get('name', '')
    params = fn.get('params', [])
    if not params:
        return ''
    p = params[0]
    pname = p.get('name', 'value')
    ptype = p.get('type', 'int')
    if 'uint8' in ptype:
        mn, mx = 0, 255
    elif 'uint16' in ptype:
        mn, mx = 0, 65535
    elif 'uint32' in ptype:
        mn, mx = 0, 4294967295
    else:
        mn, mx = 0, 100

    return f"""\
  Scenario Outline: BVA — {name} boundary values for <{pname}>
    Given {name} is called with {pname}=<{pname}>
    When the function processes the input
    Then the result is <expected>

    Examples:
      | {pname:<12} | expected  |
      | {mn:<12} | success   |
      | {mn+1:<12} | success   |
      | {mx-1:<12} | success   |
      | {mx:<12} | success   |
      | {mx+1:<12} | error     |
"""


def _concurrent_scenario(fn: dict, enriched: dict) -> str:
    name = fn.get('name', '')
    return f"""\
  Scenario: Concurrency — {name} is thread-safe under simultaneous calls
    Given 4 threads each call {name} concurrently
    When all threads complete
    Then no data races or deadlocks occur
    And all results are consistent
"""


def _generate_feature(fn: dict, enriched: dict) -> str:
    name  = fn.get('name', '')
    asil  = enriched.get('asil', 'unknown')
    tags  = _tags(fn, enriched)
    refs  = ', '.join(_req_refs(fn, enriched)) or 'N/A'

    lines = [
        f'{tags}',
        f'Feature: {name} — unit and integration tests',
        f'  # ASIL: {asil}  Requirements: {refs}',
        f'  # Auto-generated by NexTest v4',
        '',
        _DOIP_BACKGROUND,
        _happy_path_scenario(fn, enriched),
        _error_scenario(fn, enriched),
    ]

    bva = _bva_outline(fn, enriched)
    if bva:
        lines.append(bva)

    if enriched.get('complexity', 1) > 6:
        lines.append(_concurrent_scenario(fn, enriched))

    return '\n'.join(lines)


# ─── Story Builder ────────────────────────────────────────────────────────────

def _build_story(fn: dict, enriched: dict, story_id: str) -> dict:
    role     = _infer_role(fn, enriched)
    goal     = _infer_goal(fn)
    benefit  = _infer_benefit(fn, enriched)
    criteria = _acceptance_criteria(fn, enriched)
    pts      = _estimate_points(enriched)
    refs     = _req_refs(fn, enriched)
    feature  = _generate_feature(fn, enriched)

    return {
        'story_id':           story_id,
        'fn_name':            fn.get('name', ''),
        'asil':               enriched.get('asil', 'unknown'),
        'complexity':         enriched.get('complexity', 1),
        'story_points':       pts,
        'role':               role,
        'goal':               goal,
        'benefit':            benefit,
        'statement':          f'As a {role}, I want to {goal}, so that I can {benefit}.',
        'acceptance_criteria': criteria,
        'requirement_refs':   refs,
        'gherkin_feature':    feature,
        'tags':               _tags(fn, enriched).split(),
    }


def _build_epic(functions: list[dict], enriched_list: list[dict]) -> list[dict]:
    """Group functions into epics by class/namespace prefix."""
    groups: dict[str, list] = {}
    for fn, en in zip(functions, enriched_list):
        name  = fn.get('name', '')
        # Use class name if available, else first word of function
        key = fn.get('class', None)
        if not key:
            parts = re.split(r'(?=[A-Z])|_', name)
            key = parts[0] if parts else 'General'
        groups.setdefault(key, []).append((fn, en))

    epics = []
    for epic_name, pairs in groups.items():
        total_pts = sum(_estimate_points(en) for _, en in pairs)
        asils     = list({en.get('asil', 'unknown') for _, en in pairs})
        epics.append({
            'epic_name':     epic_name,
            'function_count': len(pairs),
            'total_points':  total_pts,
            'asil_levels':   asils,
            'functions':     [fn['name'] for fn, _ in pairs],
        })
    return epics


# ─── StoriesEngine ────────────────────────────────────────────────────────────

class StoriesEngine:
    def __init__(self):
        self._stories: list[dict] = []
        self._features: dict[str, str] = {}   # fn_name → gherkin text

    def analyse(self, fn: dict, enriched: dict, idx: int) -> dict:
        story_id = f'US-{idx+1:04d}'
        story    = _build_story(fn, enriched, story_id)
        self._stories.append(story)
        self._features[fn.get('name', story_id)] = story['gherkin_feature']
        return story

    def build_report(
        self, functions: list[dict], enriched_list: list[dict]
    ) -> dict:
        for idx, (fn, en) in enumerate(zip(functions, enriched_list)):
            self.analyse(fn, en, idx)

        total_pts   = sum(s['story_points'] for s in self._stories)
        by_asil     = {}
        by_tag      = {}
        for s in self._stories:
            a = s['asil']
            by_asil[a] = by_asil.get(a, 0) + 1
            for t in s['tags']:
                by_tag[t] = by_tag.get(t, 0) + 1

        epics = _build_epic(functions, enriched_list)

        return {
            'meta': {
                'date':    time.strftime('%Y-%m-%d'),
                'version': 'NexTest v4',
            },
            'summary': {
                'total_stories':     len(self._stories),
                'total_story_points': total_pts,
                'epics':             len(epics),
                'by_asil':           by_asil,
                'by_tag':            by_tag,
            },
            'epics':   epics,
            'stories': self._stories[:30],   # first 30 for dashboard
            'features_preview': {
                k: v for k, v in list(self._features.items())[:5]
            },
        }

    def save(self, report: dict, output_dir: str = 'stories') -> list[str]:
        os.makedirs(output_dir, exist_ok=True)
        feat_dir = os.path.join(output_dir, 'features')
        os.makedirs(feat_dir, exist_ok=True)

        saved = []

        # JSON report
        rpt_path = os.path.join(output_dir, 'stories_report.json')
        with open(rpt_path, 'w', encoding='utf-8') as f:
            json.dump(report, f, indent=2)
        saved.append(rpt_path)

        # Individual .feature files
        for fn_name, gherkin in self._features.items():
            safe = re.sub(r'[^\w]', '_', fn_name)
            feat_path = os.path.join(feat_dir, f'{safe}.feature')
            with open(feat_path, 'w', encoding='utf-8') as f:
                f.write(gherkin)
            saved.append(feat_path)

        # Markdown story card summary
        md_path = os.path.join(output_dir, 'story_cards.md')
        with open(md_path, 'w', encoding='utf-8') as f:
            f.write('# NexTest — User Story Cards\n\n')
            f.write(f'Generated: {report["meta"]["date"]}  \n')
            f.write(f'Total Stories: {report["summary"]["total_stories"]}  \n')
            f.write(f'Total Story Points: {report["summary"]["total_story_points"]}  \n\n')
            for s in report.get('stories', []):
                f.write(f'---\n')
                f.write(f'### {s["story_id"]} — `{s["fn_name"]}`\n')
                f.write(f'**ASIL:** {s["asil"]}  **Points:** {s["story_points"]}  \n')
                f.write(f'**Story:** {s["statement"]}  \n\n')
                f.write('**Acceptance Criteria:**\n')
                for ac in s['acceptance_criteria']:
                    f.write(f'- {ac}\n')
                f.write('\n')
        saved.append(md_path)

        return saved
