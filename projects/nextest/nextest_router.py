import json, re, os, subprocess, tempfile, threading, time, urllib.request, urllib.error
from typing import Optional
from nextest_analyzer import estimate_complexity, infer_asil, infer_coverage_tags

MODEL_FAST    = 'gemma2b:latest'
MODEL_PRIMARY = 'qwen-coder:latest'
MODEL_DEEP    = 'qwen-coder:latest'

OLLAMA_API  = 'http://localhost:11434/api/generate'
OLLAMA_TAGS = 'http://localhost:11434/api/tags'
THRESH_FAST = 3
THRESH_MID  = 8
CHUNK_TIMEOUT  = 90
TOTAL_TIMEOUT  = 240
MAX_RETRIES    = 2
BACKOFF        = 8
COMPILE_CHECK  = False

class _Watchdog:
    def __init__(self, seconds):
        self.seconds = seconds
        self.fired   = False
        self._t      = threading.Timer(seconds, self._fire)
        self._t.daemon = True
    def _fire(self): self.fired = True
    def __enter__(self): self._t.start(); return self
    def __exit__(self, *_): self._t.cancel()

def check_ollama():
    try:
        with urllib.request.urlopen(OLLAMA_TAGS, timeout=4) as r:
            return [m['name'] for m in json.loads(r.read()).get('models', [])]
    except:
        return []

def route_model(fn, available):
    complexity = estimate_complexity(fn['body'])
    asil       = infer_asil(fn['name'])
    if complexity <= THRESH_FAST:
        preferred = MODEL_FAST
    elif complexity > THRESH_MID and asil in ('C', 'D'):
        preferred = MODEL_DEEP
    else:
        preferred = MODEL_PRIMARY
    if preferred in available:
        return preferred
    for fallback in [MODEL_PRIMARY, MODEL_FAST, MODEL_DEEP]:
        if fallback in available:
            return fallback
    return available[0] if available else MODEL_PRIMARY

_SYSTEM = """
You are a senior Automotive Software Verification Engineer.

Generate NexTest unit tests only.

STRICT RULES

1. Output raw C++ only.
2. No markdown.
3. No backticks.
4. No explanations.
5. No comments.
6. No #include.
7. No main().
8. Do not invent APIs.
9. Do not invent structs.
10. Do not invent enums.
11. Do not invent constants.
12. Do not invent variables.
13. Only use symbols visible in the supplied function.
14. Every test must contain ASSERT macros.
15. Every test must directly exercise the target function.

REQUIRED TESTS

Generate exactly:

UNIT_TEST(FunctionName, NominalCase)
UNIT_TEST(FunctionName, ZeroInput)
UNIT_TEST(FunctionName, BoundaryMax)
UNIT_TEST(FunctionName, NegativeInput)

TEST DESIGN

Apply:
- Equivalence Partitioning
- Boundary Value Analysis
- Negative Testing
- Error Handling Validation

If conditional logic exists:
- include MC/DC-oriented assertions

If pointers exist:
- include nullptr tests

If float/double exist:
- use ASSERT_NEAR

If behaviour is unclear:
- use defensive assertions
- do not invent behaviour

Preferred assertions:
ASSERT_TRUE
ASSERT_FALSE
ASSERT_NE
ASSERT_NO_THROW
ASSERT_THROW

Output only valid NexTest UNIT_TEST blocks.
"""

def build_prompt(fn, near_miss_context=''):
    asil = infer_asil(fn['name'])
    coverage = infer_coverage_tags(fn['body'])
    complexity = estimate_complexity(fn['body'])

    hints = []

    if 'MC/DC' in coverage:
        hints.append(
            'Generate independent condition tests for each && and || decision path.'
        )

    if 'floating-point' in coverage:
        hints.append(
            'Use ASSERT_NEAR for floating point values.'
        )

    if 'null-check' in coverage:
        hints.append(
            'Generate nullptr validation tests.'
        )

    if 'boundary' in coverage:
        hints.append(
            'Generate minimum, minimum+1, maximum-1 and maximum boundary cases.'
        )

    if asil in ('C', 'D'):
        hints.append(
            f'ASIL-{asil}: include defensive, fault-injection and safety-oriented tests.'
        )

    hint_block = (
        '\nSPECIAL REQUIREMENTS:\n' +
        '\n'.join(f'- {h}' for h in hints)
    ) if hints else ''

    context_block = (
        '\nREFERENCE TEST:\n'
        'Use only for structure.\n'
        'Do NOT copy names, APIs, variables, assertions or expected values.\n'
        + near_miss_context[:1500] + '\n'
    ) if near_miss_context else ''

    return f"""
FUNCTION NAME:
{fn['name']}

RETURN TYPE:
{fn.get('ret_type', 'unknown')}

COMPLEXITY:
{complexity}

ASIL:
{asil}

COVERAGE TAGS:
{', '.join(coverage)}

{hint_block}

{context_block}

TARGET FUNCTION SOURCE:
{fn['body']}

TASK

Generate NexTest automotive unit tests.

Generate EXACTLY these four tests:

UNIT_TEST({fn['name']}, NominalCase)
UNIT_TEST({fn['name']}, ZeroInput)
UNIT_TEST({fn['name']}, BoundaryMax)
UNIT_TEST({fn['name']}, NegativeInput)

TEST GENERATION RULES

1. Output raw C++ only.
2. No markdown.
3. No comments explaining your reasoning.
4. No #include.
5. No main().
6. No pseudocode.
7. Do not invent APIs.
8. Do not invent structs.
9. Do not invent enums.
10. Do not invent constants.
11. Do not invent fields.
12. Only use symbols visible in the supplied function.
13. Every test must contain ASSERT macros.
14. Every test must directly exercise the target function.
15. Prefer defensive tests if behaviour is unclear.
16. Do NOT create fake expected values.
17. If exact return values are unknown, use:
    ASSERT_TRUE
    ASSERT_FALSE
    ASSERT_NE
    ASSERT_NO_THROW
    ASSERT_THROW

AUTOMOTIVE TEST DESIGN

Apply:
- Equivalence Partitioning
- Boundary Value Analysis
- Negative Testing
- Error Handling Validation

For ASIL-C or ASIL-D:
- Add fault handling checks
- Add invalid input checks
- Add safety-oriented assertions

OUTPUT ONLY VALID NexTest UNIT_TEST BLOCKS.
"""

def _stream(prompt, model):
    payload = json.dumps({
        'model': model, 'prompt': prompt, 'system': _SYSTEM, 'stream': True,
        'options': {'temperature': 0.05, 'top_p': 0.9, 'num_predict': 900}
    }).encode()
    req = urllib.request.Request(OLLAMA_API, data=payload,
        headers={'Content-Type': 'application/json'}, method='POST')
    parts = []
    try:
        with urllib.request.urlopen(req, timeout=CHUNK_TIMEOUT) as r:
            while True:
                line = r.readline()
                if not line: break
                try:
                    chunk = json.loads(line.decode())
                    parts.append(chunk.get('response', ''))
                    if len(parts) % 60 == 0: print('.', end='', flush=True)
                    if chunk.get('done'): print(); break
                except json.JSONDecodeError:
                    continue
        return ''.join(parts).strip() or None
    except Exception:
        partial = ''.join(parts).strip()
        return partial if len(partial) > 80 else None

def call_ollama(fn, model, near_miss_context=''):
    prompt = build_prompt(fn, near_miss_context)
    for attempt in range(1, MAX_RETRIES + 1):
        print('    -> ' + model + ' (attempt ' + str(attempt) + '/' + str(MAX_RETRIES) + ')')
        with _Watchdog(TOTAL_TIMEOUT) as wd:
            result = _stream(prompt, model)
        if wd.fired:
            if result and len(result) > 100:
                print('    Watchdog fired - partial result usable')
                return result
            wait = BACKOFF * (2 ** (attempt - 1))
            print('    Watchdog fired - retrying in ' + str(wait) + 's')
            if attempt < MAX_RETRIES: time.sleep(wait)
            continue
        if result: return result
        wait = BACKOFF * (2 ** (attempt - 1))
        print('    Empty response - retrying in ' + str(wait) + 's')
        if attempt < MAX_RETRIES: time.sleep(wait)
    print('    All ' + str(MAX_RETRIES) + ' attempts failed')
    return None

def validate(test_code, fn, source_path=''):
    name = fn['name']

    if name not in test_code:
        return False, f'Function name {name} not found in output'

    if 'UNIT_TEST(' not in test_code:
        return False, 'No UNIT_TEST blocks found'

    unit_count = test_code.count('UNIT_TEST(')

    if unit_count < 4:
        return False, f'Expected >=4 UNIT_TEST blocks, found {unit_count}'

    assert_count = len(
        re.findall(
            r'\bASSERT_',
            test_code
        )
    )

    if assert_count < 4:
        return False, f'Too few ASSERT macros ({assert_count})'

    if 'TODO' in test_code:
        return False, 'Placeholder TODO detected'

    if 'FIXME' in test_code:
        return False, 'Placeholder FIXME detected'

    if '#include' in test_code:
        return False, 'Generated #include directives'

    if re.search(
        r'\bint\s+main\s*\(',
        test_code
    ):
        return False, 'Generated main() function'

    if '```' in test_code:
        return False, 'Markdown output detected'

    if test_code.count(name) < 2:
        return False, 'Target function not sufficiently exercised'

    if (
        assert_count == 4 and
        test_code.count('ASSERT_NO_THROW') >= 4
    ):
        return False, 'Only ASSERT_NO_THROW tests generated'

    return True, ''

def score_generated_test(test_code, fn):

    score = 0

    unit_tests = test_code.count('UNIT_TEST(')
    asserts = len(re.findall(r'\bASSERT_', test_code))

    score += min(unit_tests * 10, 40)
    score += min(asserts * 3, 20)

    if fn['name'] in test_code:
        score += 10

    for name in (
        'NominalCase',
        'ZeroInput',
        'BoundaryMax',
        'NegativeInput'
    ):
        if name in test_code:
            score += 5

    if 'ASSERT_NO_THROW' in test_code:
        score -= 10

    if '#include' in test_code:
        score -= 50

    return max(0, min(score, 100))