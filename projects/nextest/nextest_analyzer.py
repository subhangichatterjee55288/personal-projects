"""
nextest_analyzer.py  —  C++ Analysis Engine (v2 — fixed extractor)
"""

import re

_SKIP = {
    'if', 'for', 'while', 'switch', 'catch', 'return',
    'operator', 'SetUp', 'TearDown',
    'TEST', 'UNIT_TEST', 'INTEGRATION_TEST', 'COMPONENT_TEST',
    'GTEST_TEST', 'TEST_F', 'TEST_P',
    'EXPECT_EQ', 'ASSERT_EQ', 'EXPECT_TRUE', 'ASSERT_TRUE',
    'EXPECT_NE', 'ASSERT_NE', 'EXPECT_FALSE', 'ASSERT_FALSE',
    'EXPECT_NEAR', 'ASSERT_NEAR', 'EXPECT_THROW', 'ASSERT_THROW',
}

def _strip_comments(source: str) -> str:
    source = re.sub(r'/\*.*?\*/', lambda m: '\n' * m.group(0).count('\n'), source, flags=re.DOTALL)
    source = re.sub(r'//[^\n]*', '', source)
    return source

def _extract_body_from(source: str, open_brace_pos: int) -> str:
    depth = 0
    i = open_brace_pos
    while i < len(source):
        c = source[i]
        if c == '{':
            depth += 1
        elif c == '}':
            depth -= 1
            if depth == 0:
                return source[open_brace_pos: i + 1]
        i += 1
    return source[open_brace_pos:]

def extract_functions(source: str) -> list:
    clean = _strip_comments(source)
    functions = []
    seen = set()
    i = 0

    while i < len(clean):
        if clean[i] != '{':
            i += 1
            continue

        brace_pos = i
        ctx_start = max(0, brace_pos - 300)
        ctx = clean[ctx_start: brace_pos]

        rp = ctx.rfind(')')
        if rp == -1:
            i += 1
            continue

        close_paren_abs = ctx_start + rp

        depth = 0
        k = close_paren_abs
        while k >= 0:
            if clean[k] == ')':
                depth += 1
            elif clean[k] == '(':
                depth -= 1
                if depth == 0:
                    break
            k -= 1

        if k < 0:
            i += 1
            continue

        open_paren_abs = k

        m = open_paren_abs - 1
        while m >= 0 and clean[m] in ' \t\n\r':
            m -= 1

        if m < 0 or not (clean[m].isalnum() or clean[m] in '_:~'):
            i += 1
            continue

        name_end = m + 1
        while m >= 0 and (clean[m].isalnum() or clean[m] in '_:~'):
            m -= 1
        name_start = m + 1

        raw_name = clean[name_start:name_end]
        bare_name = raw_name.split('::')[-1].lstrip('~')

        if not bare_name or bare_name in _SKIP or bare_name[0].isdigit():
            i += 1
            continue

        if bare_name.isupper() and len(bare_name) > 3:
            i += 1
            continue

        if bare_name in seen:
            i += 1
            continue

        pre_name = clean[ctx_start: name_start].strip()
        ret_match = re.search(
            r'(?:^|[;{}])\s*'
            r'((?:(?:static|inline|virtual|explicit|constexpr)\s+)*'
            r'(?:const\s+)?'
            r'[\w:]+(?:\s*<[^>{}]*>)?'
            r'(?:\s*[*&]+)?'
            r'(?:\s*::\s*[\w:]+(?:\s*<[^>{}]*>)?(?:\s*[*&]+)?)*'
            r')\s*$',
            pre_name,
            re.DOTALL
        )
        if ret_match:
            ret_type = ret_match.group(1).strip()
            ret_type = re.sub(
                r'^(?:static|inline|virtual|explicit|constexpr)\s+', '', ret_type
            ).strip()
        else:
            ret_type = 'auto'

        body = _extract_body_from(clean, brace_pos)
        inner = body[1:-1].strip()
        if not inner:
            i += 1
            continue

        line_no = source[:brace_pos].count('\n') + 1
        seen.add(bare_name)
        functions.append({
            'name':     bare_name,
            'ret_type': ret_type,
            'body':     body,
            'line_no':  line_no,
        })

        i = brace_pos + len(body)

    return functions


def estimate_complexity(body: str) -> int:
    score = 1
    for kw in ['if', 'else if', 'for', 'while', 'do', 'case', 'catch']:
        score += len(re.findall(r'\b' + kw + r'\b', body))
    score += body.count('&&')
    score += body.count('||')
    score += body.count('?')
    return score


_ASIL_KEYWORDS = {
    'D': ['brake','braking','steer','steering','safety','fault','watchdog',
          'emergency','shutdown','airbag','seatbelt','abort','failsafe',
          'fail_safe','decelerat','collision','critical','safe_state',
          'safestate','interlock','routing_activation','alive_check','power_mode'],
    'C': ['control','actuator','actuate','drive','throttle','torque',
          'enable','disable','activate','deactivate','command','cmd',
          'diagnostic','vehicle_identify','entity_status'],
    'B': ['sensor','measure','input','read','parse','decode','filter',
          'sample','acquire','monitor','detect','diagnos','header',
          'payload','socket','connect','receive','send','discover','identify'],
    'A': ['log','logger','logging','display','print','report','notify',
          'debug','trace','format','serialize','tostring','setconfig','getconfig'],
}


def infer_asil(fn_name: str, domain: str = 'automotive') -> str:
    name_lower = fn_name.lower()
    for level in ['D', 'C', 'B', 'A']:
        if any(kw in name_lower for kw in _ASIL_KEYWORDS[level]):
            return level
    return 'unknown'


def infer_coverage_tags(body: str) -> list:
    tags = ['nominal']
    if re.search(r'\bif\b|\bswitch\b', body):      tags.append('branch')
    if re.search(r'&&|\|\|', body):                 tags.append('MC/DC')
    if re.search(r'\bfloat\b|\bdouble\b', body):   tags.append('floating-point')
    if re.search(r'[<>]=?|==|!=', body):            tags.append('boundary')
    if re.search(r'\btry\b|\bcatch\b|\bthrow\b', body): tags.append('exception')
    if re.search(r'\bnullptr\b|\bNULL\b', body):   tags.append('null-check')
    return tags


def normalise_body(body: str) -> str:
    s = re.sub(r'/\*.*?\*/', '', body, flags=re.DOTALL)
    s = re.sub(r'//.*?$', '', s, flags=re.MULTILINE)
    s = re.sub(r'"[^"]*"', 'STR', s)
    s = re.sub(r"'[^']*'", 'STR', s)
    s = re.sub(r'\b0x[0-9a-fA-F]+\b', 'NUM', s)
    s = re.sub(r'\b\d+\.?\d*([eE][+-]?\d+)?\b', 'NUM', s)
    s = re.sub(r'\s+', ' ', s).strip()
    return s.lower()


def analyse(fn: dict, domain: str = 'automotive') -> dict:
    body = fn['body']
    return {
        **fn,
        'complexity':      estimate_complexity(body),
        'asil':            infer_asil(fn['name'], domain),
        'coverage_tags':   infer_coverage_tags(body),
        'body_normalised': normalise_body(body),
    }

def score_generated_test(test_code, fn):
    score = 0

    unit_tests = test_code.count('UNIT_TEST(')
    asserts = len(re.findall(r'\bASSERT_', test_code))

    score += min(unit_tests * 10, 40)
    score += min(asserts * 5, 30)

    if fn['name'] in test_code:
        score += 10

    if 'NominalCase' in test_code:
        score += 5

    if 'ZeroInput' in test_code:
        score += 5

    if 'BoundaryMax' in test_code:
        score += 5

    if 'NegativeInput' in test_code:
        score += 5

    return min(score, 100)