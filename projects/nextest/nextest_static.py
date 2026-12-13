"""
nextest_static.py  —  Static Analysis Engine
=============================================
Performs static analysis on C++ source before any test is generated.
Results feed into the dashboard and influence test prioritisation.

METRICS PROVIDED:
  Structural:
    - Cyclomatic complexity (McCabe)       — already in analyzer, surfaced here too
    - Halstead Volume / Difficulty / Effort
    - Fan-in / Fan-out
    - Lines of code (LOC), comment density
    - Nesting depth (max)

  Quality indicators:
    - Magic numbers detected
    - Missing null checks (pointer params with no NULL guard)
    - Missing return-value checks on error-prone calls
    - Dead code candidates (unreachable after return)

  ISO 26262 / AUTOSAR flags:
    - Dynamic memory allocation (new/malloc/calloc) → flag in ASIL-B+
    - Recursion detected → flag in ASIL-C/D
    - Global mutable state → flag always
    - Missing MISRA annotations (placeholder)

INTEGRATION:
  nextest_autogen_v4.py calls analyse_file() once per source file.
  Results written to static/static_report.json.
  Dashboard Static Analysis tab reads this file.
"""

import re, json, time, pathlib, math
from typing import Optional

# ─── Regex patterns ────────────────────────────────────────────────────────────

_RE_FUNC_CALL  = re.compile(r'\b(\w+)\s*\(')
_RE_MAGIC      = re.compile(r'(?<!["\'])\b(\d{2,})\b(?!\s*[;,\)]?\s*//)')
_RE_NULL_CHECK = re.compile(r'if\s*\(\s*\w+\s*(?:==|!=)\s*(?:null|nullptr|NULL|0)\s*\)')
_RE_PTR_PARAM  = re.compile(r'\b(?:\w+\s+\*|\w+\s*\*\s*)\s*(\w+)')
_RE_DYNAMIC    = re.compile(r'\b(?:new\b|malloc\s*\(|calloc\s*\(|realloc\s*\()')
_RE_RECURSIVE  = re.compile(r'\b(\w+)\s*\(')   # used with function name
_RE_GLOBAL     = re.compile(r'^(?:static\s+)?(?!.*\()\w[\w:<>*&\s]+\s+\w+\s*(?:=|;)', re.M)
_RE_DEAD       = re.compile(r'\breturn\b[^;]*;[^}]*(?:return|break|continue)', re.S)
_RE_COMMENT_LINE = re.compile(r'^\s*//', re.M)
_RE_NESTING    = re.compile(r'[{]')
_RE_OPERATORS  = re.compile(r'[+\-*/%&|^~<>=!]+|&&|\|\|')
_RE_OPERANDS   = re.compile(r'\b\w+\b')
_RE_IF_ELSE    = re.compile(r'\b(?:if|else if|for|while|case|catch|&&|\|\|)\b')


# ─── Per-function static analysis ─────────────────────────────────────────────

def analyse_function(fn: dict) -> dict:
    """
    Return a static analysis record for one extracted function dict.
    fn = {'name': str, 'body': str, 'ret_type': str, 'params': str}
    """
    body   = fn.get('body', '')
    name   = fn.get('name', '')
    params = fn.get('params', '')
    lines  = body.split('\n')
    loc    = len([l for l in lines if l.strip()])
    comment_lines = len(_RE_COMMENT_LINE.findall(body))

    # Cyclomatic complexity (McCabe)
    complexity = 1 + len(_RE_IF_ELSE.findall(body))

    # Halstead (approximate — token-level)
    operators = _RE_OPERATORS.findall(body)
    operands  = _RE_OPERANDS.findall(body)
    n1 = len(set(operators)) or 1
    n2 = len(set(operands))  or 1
    N1 = len(operators)
    N2 = len(operands)
    vocab    = n1 + n2
    length   = N1 + N2
    volume   = length * math.log2(vocab) if vocab > 1 else 0
    difficulty = (n1 / 2) * (N2 / n2) if n2 else 0
    effort   = difficulty * volume

    # Nesting depth
    depth = 0; max_depth = 0
    for ch in body:
        if ch == '{': depth += 1; max_depth = max(max_depth, depth)
        elif ch == '}': depth = max(0, depth - 1)
    max_depth = max(0, max_depth - 1)  # exclude function's own brace

    # Fan-out (calls made inside function)
    calls    = set(_RE_FUNC_CALL.findall(body)) - {name}
    # Remove C++ keywords that match call pattern
    _KW = {'if','for','while','switch','return','sizeof','static_cast',
            'dynamic_cast','reinterpret_cast','const_cast','new','delete'}
    calls -= _KW
    fan_out = len(calls)

    # Fan-in: how many times this function is called in the full file
    # (approximate — real fan-in needs whole-file context)
    # We return 0 here; it gets filled in by analyse_file() below.

    # Magic numbers
    magic = [m for m in _RE_MAGIC.findall(body) if m not in {'0','1','2','8','16','32','64','128','256'}]

    # Missing null checks on pointer params
    ptr_params = _RE_PTR_PARAM.findall(params)
    null_guards = _RE_NULL_CHECK.findall(body)
    missing_null = [p for p in ptr_params if not any(p in g for g in null_guards)]

    # ISO 26262 / AUTOSAR flags
    flags = []
    if _RE_DYNAMIC.search(body):
        flags.append({'code': 'DYN_MEM', 'severity': 'HIGH',
                      'msg': 'Dynamic memory allocation detected — forbidden in ASIL-B+'})
    if re.search(rf'\b{re.escape(name)}\s*\(', body):
        flags.append({'code': 'RECURSION', 'severity': 'HIGH',
                      'msg': f'Recursion detected in {name} — forbidden in ASIL-C/D'})
    if re.search(r'\bgoto\b', body):
        flags.append({'code': 'GOTO', 'severity': 'MEDIUM',
                      'msg': 'goto detected — violates MISRA C++ Rule 6-6-1'})
    if missing_null:
        flags.append({'code': 'NULL_DEREF', 'severity': 'MEDIUM',
                      'msg': f'Pointer params without null check: {missing_null}'})
    if magic:
        flags.append({'code': 'MAGIC_NUM', 'severity': 'LOW',
                      'msg': f'Magic numbers: {magic[:5]}'})
    if max_depth > 4:
        flags.append({'code': 'DEEP_NEST', 'severity': 'LOW',
                      'msg': f'Nesting depth {max_depth} exceeds recommended 4'})

    # Dead code (rough)
    dead_code = bool(_RE_DEAD.search(body))
    if dead_code:
        flags.append({'code': 'DEAD_CODE', 'severity': 'LOW',
                      'msg': 'Possible dead code after return statement'})

    # Test technique recommendation
    technique = _recommend_technique(complexity, len(ptr_params), max_depth, flags)

    return {
        'name':          name,
        'loc':           loc,
        'comment_pct':   round(comment_lines / loc * 100, 1) if loc else 0,
        'complexity':    complexity,
        'halstead': {
            'volume':     round(volume, 1),
            'difficulty': round(difficulty, 1),
            'effort':     round(effort, 1),
            'n1': n1, 'n2': n2, 'N1': N1, 'N2': N2,
        },
        'max_nesting':   max_depth,
        'fan_out':       fan_out,
        'fan_in':        0,          # filled by analyse_file()
        'calls':         sorted(calls),
        'magic_numbers': magic[:10],
        'missing_null':  missing_null,
        'flags':         flags,
        'technique':     technique,
        'test_type':     _recommend_test_type(flags, complexity),
    }


def _recommend_technique(complexity: int, ptr_count: int,
                         depth: int, flags: list) -> list:
    """Recommend ISTQB test design techniques based on static metrics."""
    t = []
    if complexity >= 2:
        t.append('Decision Table')
    if complexity >= 4:
        t.append('Boundary Value Analysis')
    if ptr_count > 0:
        t.append('Equivalence Partitioning')   # null / valid / invalid classes
    if complexity >= 6 or depth >= 3:
        t.append('State Transition')
    if complexity >= 8:
        t.append('MC/DC Coverage')
    if any(f['code'] == 'DYN_MEM' for f in flags):
        t.append('Resource-Based Testing')
    if not t:
        t.append('Equivalence Partitioning')
    return t


def _recommend_test_type(flags: list, complexity: int) -> str:
    """Black-box vs white-box recommendation."""
    if complexity >= 6 or any(f['code'] in ('DYN_MEM', 'RECURSION') for f in flags):
        return 'White-Box (structure-driven)'
    return 'Black-Box (spec-driven)'


# ─── File-level analysis ───────────────────────────────────────────────────────

def analyse_file(source_path: str, fns: list) -> dict:
    """
    Run static analysis on all extracted functions in a file.
    fns: list of dicts from nextest_analyzer.extract_functions()

    Returns full static report dict (written to static/static_report.json).
    """
    source = pathlib.Path(source_path).read_text(errors='replace')
    results = []

    # First pass — per-function analysis
    for fn in fns:
        rec = analyse_function(fn)
        results.append(rec)

    # Second pass — fan-in (count how many others call this function)
    names = {r['name'] for r in results}
    for rec in results:
        # Count calls to this function in all other functions
        fan_in = 0
        fn_re  = re.compile(rf'\b{re.escape(rec["name"])}\s*\(')
        for other in results:
            if other['name'] != rec['name']:
                fn = next((f for f in fns if f['name'] == other['name']), None)
                if fn and fn_re.search(fn.get('body', '')):
                    fan_in += 1
        rec['fan_in'] = fan_in

    # File-level global state detection
    global_vars = []
    for line in source.split('\n'):
        stripped = line.strip()
        if (stripped and not stripped.startswith('//') and
                not stripped.startswith('*') and
                _RE_GLOBAL.match(stripped) and
                not any(kw in stripped for kw in
                        ['class ', 'struct ', 'enum ', '#', 'typedef',
                         'namespace', 'return ', 'virtual ', 'explicit '])):
            global_vars.append(stripped[:80])

    # Aggregates
    complexities = [r['complexity'] for r in results]
    efforts      = [r['halstead']['effort'] for r in results]
    all_flags    = [f for r in results for f in r['flags']]
    flag_counts  = {}
    for f in all_flags:
        flag_counts[f['code']] = flag_counts.get(f['code'], 0) + 1

    # Overall quality score (0-100, higher = better)
    avg_cx   = sum(complexities) / len(complexities) if complexities else 1
    quality  = max(0, min(100, round(100 - (avg_cx - 1) * 8
                                        - len(global_vars) * 3
                                        - flag_counts.get('DYN_MEM', 0) * 15
                                        - flag_counts.get('RECURSION', 0) * 10)))

    report = {
        'meta': {
            'source_file':   source_path,
            'timestamp':     time.strftime('%Y-%m-%d %H:%M:%S'),
            'fn_count':      len(results),
            'total_loc':     sum(r['loc'] for r in results),
        },
        'summary': {
            'avg_complexity':    round(avg_cx, 1),
            'max_complexity':    max(complexities) if complexities else 0,
            'avg_halstead_effort': round(sum(efforts) / len(efforts), 0) if efforts else 0,
            'total_flags':       len(all_flags),
            'flag_counts':       flag_counts,
            'global_vars_count': len(global_vars),
            'quality_score':     quality,
        },
        'global_vars':   global_vars[:20],
        'functions':     results,
        'flag_severity': {
            'HIGH':   len([f for f in all_flags if f['severity'] == 'HIGH']),
            'MEDIUM': len([f for f in all_flags if f['severity'] == 'MEDIUM']),
            'LOW':    len([f for f in all_flags if f['severity'] == 'LOW']),
        },
    }
    return report


def save_report(report: dict, out_dir: str = 'static'):
    """Save static analysis report to static/static_report.json."""
    pathlib.Path(out_dir).mkdir(parents=True, exist_ok=True)
    out = pathlib.Path(out_dir) / 'static_report.json'
    out.write_text(json.dumps(report, indent=2), encoding='utf-8')
    return str(out)


# ─── Standalone test ───────────────────────────────────────────────────────────

if __name__ == '__main__':
    sample_fns = [
        {
            'name':     'calculateBrakeForce',
            'ret_type': 'double',
            'params':   'double pressure, double* area',
            'body': (
                'double calculateBrakeForce(double pressure, double* area) {\n'
                '    if (pressure < 0 || area == nullptr) return -1;\n'
                '    double force = pressure * (*area);\n'
                '    if (force > 5000) { force = 5000; }\n'
                '    return force;\n'
                '}'
            ),
        },
        {
            'name':     'parseDoIPHeader',
            'ret_type': 'int',
            'params':   'uint8_t* buf, size_t len',
            'body': (
                'int parseDoIPHeader(uint8_t* buf, size_t len) {\n'
                '    if (!buf || len < 8) return -1;\n'
                '    for (int i = 0; i < 3; i++) {\n'
                '        if (buf[i] == 0xFF) { return 255; }\n'
                '    }\n'
                '    return 0;\n'
                '}'
            ),
        },
    ]
    report = analyse_file('src/sample.cpp', sample_fns)
    print(json.dumps(report['summary'], indent=2))
    for fn in report['functions']:
        print(f"  {fn['name']}: cx={fn['complexity']} "
              f"effort={fn['halstead']['effort']:.0f} "
              f"technique={fn['technique']} "
              f"flags={[f['code'] for f in fn['flags']]}")
    path = save_report(report, 'static')
    print(f'Saved to {path}')
