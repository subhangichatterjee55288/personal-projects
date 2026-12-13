"""
nextest_checklist.py — Checklist Testing & Error Guessing
==========================================================
Implements experience-based testing:

  CHECKLIST TESTING:
    - Domain-specific checklists for DoIP, AUTOSAR, SOME/IP
    - ISO 26262 compliance checklist
    - General C++ safety checklist (null, overflow, resource leak)
    - Per-function checklist items (derived from signature + body analysis)

  ERROR GUESSING:
    - Automotive defect patterns (from MISRA-C, AUTOSAR, industry experience)
    - Common off-by-one errors in protocol parsing
    - Race conditions in socket/thread code
    - Memory management errors (new/delete mismatch, use-after-free)
    - DoIP-specific error patterns (malformed headers, timeout edge cases)

  EXPLORATORY TESTING SUPPORT:
    - Session charter templates (mission, time-box, area, risks)
    - Defect taxonomy for DoIP/AUTOSAR
    - Heuristics (FEW HICCUPPS adapted for automotive)

Output: checklists_report.json (read by dashboard Checklist tab)

USAGE:
    from nextest_checklist import ChecklistEngine
    ce = ChecklistEngine()
    items = ce.checklist_for_function(fn, enriched)
    guesses = ce.error_guesses_for_function(fn, enriched)
    report = ce.build_report(all_functions, all_enriched)
    ce.save(report, 'checklists/checklist_report.json')
"""

import json, os, re
from typing import Optional

# ─── Domain Checklists ────────────────────────────────────────────────────────

_DOIP_CHECKLIST = [
    {'id': 'DOIP-01', 'area': 'Protocol',
     'item': 'Verify DoIP header magic bytes (0x02FD) are validated on receive',
     'severity': 'CRITICAL', 'autosar': 'SWS_DoIP_00012'},
    {'id': 'DOIP-02', 'area': 'Protocol',
     'item': 'Payload length field matches actual received data length',
     'severity': 'CRITICAL', 'autosar': 'SWS_DoIP_00013'},
    {'id': 'DOIP-03', 'area': 'Protocol',
     'item': 'Vehicle identification response within 200ms SLA',
     'severity': 'MAJOR', 'autosar': 'SWS_DoIP_00021'},
    {'id': 'DOIP-04', 'area': 'Protocol',
     'item': 'Routing activation rejected for unknown source address',
     'severity': 'CRITICAL', 'autosar': 'SWS_DoIP_00031'},
    {'id': 'DOIP-05', 'area': 'Protocol',
     'item': 'Diagnostic message ACK/NACK correctly mapped to UDS response',
     'severity': 'MAJOR', 'autosar': 'SWS_DoIP_00041'},
    {'id': 'DOIP-06', 'area': 'Buffer',
     'item': 'Maximum payload ≤ 65535 bytes enforced (BVA boundary)',
     'severity': 'CRITICAL', 'autosar': 'SWS_DoIP_00015'},
    {'id': 'DOIP-07', 'area': 'Buffer',
     'item': 'Empty payload (0 bytes) handled without crash',
     'severity': 'MAJOR'},
    {'id': 'DOIP-08', 'area': 'Connection',
     'item': 'TCP socket FD not leaked on failed connect()',
     'severity': 'MAJOR', 'misra': 'Rule 22.1'},
    {'id': 'DOIP-09', 'area': 'Connection',
     'item': 'Socket timeout set before blocking recv()',
     'severity': 'MAJOR', 'autosar': 'SWS_DoIP_00051'},
    {'id': 'DOIP-10', 'area': 'Connection',
     'item': 'Concurrent connection limit enforced (max 15 per DoIP spec)',
     'severity': 'MODERATE'},
    {'id': 'DOIP-11', 'area': 'Security',
     'item': 'No sensitive data logged at default log level',
     'severity': 'MODERATE'},
    {'id': 'DOIP-12', 'area': 'Security',
     'item': 'Source address validated against allowed ECU address table',
     'severity': 'CRITICAL'},
]

_AUTOSAR_CHECKLIST = [
    {'id': 'ASAR-01', 'area': 'Memory',
     'item': 'No dynamic memory allocation in safety-critical path (ASIL-B+)',
     'severity': 'CRITICAL', 'misra': 'Rule 18.4', 'autosar': 'AUTOSAR_SWS_DynamicMemory'},
    {'id': 'ASAR-02', 'area': 'Memory',
     'item': 'All pointers checked for nullptr before dereference',
     'severity': 'CRITICAL', 'misra': 'Rule 1.3'},
    {'id': 'ASAR-03', 'area': 'Control',
     'item': 'No goto statements (MISRA-C Rule 15.1)',
     'severity': 'MAJOR', 'misra': 'Rule 15.1'},
    {'id': 'ASAR-04', 'area': 'Control',
     'item': 'No recursion in ASIL-C/D functions',
     'severity': 'CRITICAL', 'misra': 'Rule 17.2'},
    {'id': 'ASAR-05', 'area': 'Types',
     'item': 'Fixed-width integer types used (uint8_t, uint16_t, uint32_t)',
     'severity': 'MODERATE', 'misra': 'Rule 4.6'},
    {'id': 'ASAR-06', 'area': 'Error',
     'item': 'All function return values checked (no ignored errors)',
     'severity': 'MAJOR', 'misra': 'Rule 17.7'},
    {'id': 'ASAR-07', 'area': 'Error',
     'item': 'Error path returns a specific error code (not -1 catch-all)',
     'severity': 'MODERATE'},
    {'id': 'ASAR-08', 'area': 'Timing',
     'item': 'No unbounded loops in real-time path',
     'severity': 'CRITICAL', 'autosar': 'AUTOSAR_SWS_OS_Timing'},
    {'id': 'ASAR-09', 'area': 'Thread',
     'item': 'Shared data protected by mutex or atomic',
     'severity': 'CRITICAL', 'misra': 'Rule 5.9'},
    {'id': 'ASAR-10', 'area': 'Overflow',
     'item': 'Integer overflow guarded (check before arithmetic)',
     'severity': 'MAJOR', 'misra': 'Rule 12.4'},
]

_CPP_SAFETY_CHECKLIST = [
    {'id': 'CPP-01', 'area': 'Resource',
     'item': 'RAII used for all resource acquisitions (sockets, files, locks)',
     'severity': 'MAJOR'},
    {'id': 'CPP-02', 'area': 'Resource',
     'item': 'No raw new/delete — use smart pointers or RAII wrappers',
     'severity': 'MODERATE'},
    {'id': 'CPP-03', 'area': 'Exception',
     'item': 'Exception safety: basic/strong/no-throw guarantee documented',
     'severity': 'MODERATE'},
    {'id': 'CPP-04', 'area': 'Const',
     'item': 'const correctness: parameters that are not modified are const',
     'severity': 'MINOR'},
    {'id': 'CPP-05', 'area': 'Init',
     'item': 'All member variables initialized in constructor',
     'severity': 'MAJOR'},
    {'id': 'CPP-06', 'area': 'Buffer',
     'item': 'std::string/std::vector used instead of raw C arrays where possible',
     'severity': 'MODERATE'},
    {'id': 'CPP-07', 'area': 'Cast',
     'item': 'No C-style casts — use static_cast/reinterpret_cast explicitly',
     'severity': 'MINOR'},
    {'id': 'CPP-08', 'area': 'Thread',
     'item': 'Thread-safe initialization for singletons (C++11 local static)',
     'severity': 'MAJOR'},
]

_ISO26262_CHECKLIST = [
    {'id': 'ISO-01', 'area': 'Traceability',
     'item': 'Each test case traces to a safety requirement (ASIL-B+)',
     'severity': 'CRITICAL', 'ref': 'ISO 26262-6 §8.4.5'},
    {'id': 'ISO-02', 'area': 'Coverage',
     'item': 'ASIL-D: MC/DC coverage demonstrated for all boolean conditions',
     'severity': 'CRITICAL', 'ref': 'ISO 26262-6 Table 12'},
    {'id': 'ISO-03', 'area': 'Coverage',
     'item': 'ASIL-C: 90% branch coverage or analysis of uncovered branches',
     'severity': 'CRITICAL', 'ref': 'ISO 26262-6 Table 12'},
    {'id': 'ISO-04', 'area': 'Review',
     'item': 'Test cases peer-reviewed by second safety engineer',
     'severity': 'MAJOR', 'ref': 'ISO 26262-6 §8.4.3'},
    {'id': 'ISO-05', 'area': 'Independence',
     'item': 'Test environment independent from production code build',
     'severity': 'MAJOR', 'ref': 'ISO 26262-6 §8.4.2'},
    {'id': 'ISO-06', 'area': 'Tool',
     'item': 'Test tool qualified to TQL-4 or exemption documented',
     'severity': 'MAJOR', 'ref': 'ISO 26262-8 §11'},
    {'id': 'ISO-07', 'area': 'Regression',
     'item': 'Full regression suite run after each safety-relevant change',
     'severity': 'CRITICAL', 'ref': 'ISO 26262-6 §9'},
]

ALL_CHECKLISTS = {
    'doip':     _DOIP_CHECKLIST,
    'autosar':  _AUTOSAR_CHECKLIST,
    'cpp':      _CPP_SAFETY_CHECKLIST,
    'iso26262': _ISO26262_CHECKLIST,
}


# ─── Error Guessing Patterns ─────────────────────────────────────────────────

_ERROR_GUESS_PATTERNS = [
    {
        'id':      'EG-OBO-01',
        'category':'Off-by-one',
        'pattern': 'Buffer loop uses < instead of <=, or vice versa',
        'example': 'for(i=0; i<len; i++) vs for(i=0; i<=len; i++)',
        'test_idea':'Test buffer exactly at boundary (n) and n+1',
        'triggers':['for', 'while', 'buf', 'len', 'size', 'count'],
    },
    {
        'id':      'EG-OBO-02',
        'category':'Off-by-one',
        'pattern': 'Array indexed at [n] where valid range is [0..n-1]',
        'example': 'arr[n] instead of arr[n-1] for last element',
        'test_idea':'Access array at max valid index and max+1',
        'triggers':['array', 'vec', 'buf', '[]'],
    },
    {
        'id':      'EG-NULL-01',
        'category':'Null Pointer',
        'pattern': 'Pointer returned from factory/create not null-checked before use',
        'example': 'auto* p = createSocket(); p->send() — no null check',
        'test_idea':'Pass null pointer, verify no crash/segfault',
        'triggers':['create', 'new', 'get', 'ptr', 'pointer', '*'],
    },
    {
        'id':      'EG-RACE-01',
        'category':'Race Condition',
        'pattern': 'Connected_ flag read without lock, may be stale',
        'example': 'if(connected_) { send() } — another thread disconnects between check and send',
        'test_idea':'Multi-thread: connect + concurrent disconnect + send',
        'triggers':['thread', 'mutex', 'lock', 'connected', 'running'],
    },
    {
        'id':      'EG-TOUT-01',
        'category':'Timeout',
        'pattern': 'recv() called without timeout → blocks indefinitely if peer dies',
        'example': 'recv(sock, buf, len, 0) — no SO_RCVTIMEO set',
        'test_idea':'Call with peer that stops responding; expect timeout not hang',
        'triggers':['recv', 'receive', 'wait', 'read', 'select', 'poll'],
    },
    {
        'id':      'EG-OVF-01',
        'category':'Integer Overflow',
        'pattern': 'Payload length computed as signed int, may wrap to negative',
        'example': 'int total = hdr.length + 8; // hdr.length = UINT16_MAX → overflow',
        'test_idea':'Pass header with length=0xFFFF, verify correct handling',
        'triggers':['length', 'size', 'count', 'total', 'sum', '+'],
    },
    {
        'id':      'EG-LEAK-01',
        'category':'Resource Leak',
        'pattern': 'Socket fd not closed on early return from error path',
        'example': 'if(bind() fails) return false; // fd still open',
        'test_idea':'Force bind failure, check fd count before/after',
        'triggers':['socket', 'fd', 'file', 'open', 'create', 'connect'],
    },
    {
        'id':      'EG-ENDIAN-01',
        'category':'Endianness',
        'pattern': 'Multi-byte field not converted between host and network byte order',
        'example': 'uint16_t port = 8080; send() — should be htons(8080)',
        'test_idea':'Verify byte order with wireshark or byte-level assertion',
        'triggers':['port', 'address', 'header', 'length', 'payload'],
    },
    {
        'id':      'EG-REINIT-01',
        'category':'State',
        'pattern': 'Object reused without reset — stale state from previous call',
        'example': 'connect() called twice; second call uses stale socket fd',
        'test_idea':'Call function twice in sequence; verify clean state each time',
        'triggers':['connect', 'send', 'bind', 'init', 'start', 'open'],
    },
    {
        'id':      'EG-SIGNAL-01',
        'category':'Signal Safety',
        'pattern': 'errno checked after operations that may reset it (e.g. logging)',
        'example': 'if(recv < 0) { log(msg); if(errno==EAGAIN) }  // log may reset errno',
        'test_idea':'Verify error path captures errno before any logging call',
        'triggers':['errno', 'error', 'log', 'recv', 'send', 'connect'],
    },
]


# ─── Exploratory Testing ──────────────────────────────────────────────────────

def _charter_template(fn_name: str, area: str, risk: str, duration_min: int = 60) -> dict:
    return {
        'mission':    f'Explore {fn_name} for {area} defects',
        'area':       area,
        'risk':       risk,
        'duration':   f'{duration_min} minutes',
        'start_notes':f'Note normal behavior of {fn_name} first; then probe edges',
        'oracle':     'Crashes, assertions, unexpected return values, resource leaks',
        'debriefing': 'Log findings in nextest_defect; flag regression candidates',
    }


_FEW_HICCUPPS = {
    'F': 'Familiar — compare to functions you have tested before',
    'E': 'Explainability — can you explain why this passes/fails?',
    'W': 'World — does output match real-world DoIP protocol behavior?',
    'H': 'History — has this class of bug appeared before in automotive code?',
    'I': 'Image — does it look/feel right for an ASIL-{asil} function?',
    'C': 'Claims — does it do what the spec says?',
    'C2':'Comparable products — how does similar OSS DoIP handle this?',
    'U': 'User — what would a tester working against this code try?',
    'P': 'Purpose — does it solve the right problem?',
    'P2':'Product — is it consistent with the rest of the DoIP stack?',
    'S': 'Standards — does it follow MISRA, AUTOSAR, ISO 26262?',
}


# ─── ChecklistEngine ──────────────────────────────────────────────────────────

class ChecklistEngine:
    def __init__(self):
        self._fn_results: list[dict] = []

    def checklist_for_function(
        self, fn: dict, enriched: dict
    ) -> list[dict]:
        """
        Return applicable checklist items for a specific function.
        Filters based on body keywords and ASIL.
        """
        body = (fn.get('body', '') + ' ' + fn.get('name', '')).lower()
        asil = enriched.get('asil', fn.get('asil', 'unknown'))
        applicable = []

        # DoIP checklist — applies to all socket/doip functions
        for item in _DOIP_CHECKLIST:
            triggers = [t.lower() for t in
                        item.get('triggers', ['doip','socket','connect','send','recv'])]
            if any(t in body for t in triggers) or 'doip' in body or 'socket' in body:
                applicable.append({**item, 'source': 'doip', 'asil': asil})

        # AUTOSAR checklist — ASIL-B+ or if flags present
        if asil in ('B', 'C', 'D') or any(
                kw in body for kw in ('new ', 'malloc', 'goto', 'recursion')):
            for item in _AUTOSAR_CHECKLIST:
                applicable.append({**item, 'source': 'autosar', 'asil': asil})

        # C++ safety — always
        for item in _CPP_SAFETY_CHECKLIST:
            applicable.append({**item, 'source': 'cpp', 'asil': asil})

        # ISO 26262 — ASIL-B+
        if asil in ('B', 'C', 'D'):
            for item in _ISO26262_CHECKLIST:
                applicable.append({**item, 'source': 'iso26262', 'asil': asil})

        return applicable

    def error_guesses_for_function(
        self, fn: dict, enriched: dict
    ) -> list[dict]:
        """
        Return relevant error guessing patterns for a function.
        Matched by trigger keywords in function name + body.
        """
        body = (fn.get('body', '') + ' ' + fn.get('name', '')).lower()
        matched = []
        for pattern in _ERROR_GUESS_PATTERNS:
            triggers = [t.lower() for t in pattern.get('triggers', [])]
            if any(t in body for t in triggers):
                matched.append({
                    **pattern,
                    'fn_name': fn['name'],
                    'asil':    enriched.get('asil', 'unknown'),
                })
        return matched

    def exploratory_charters(
        self, fn: dict, enriched: dict
    ) -> list[dict]:
        """Generate exploratory session charters for a function."""
        asil     = enriched.get('asil', 'unknown')
        cx       = enriched.get('complexity', 1)
        charters = []

        if 'socket' in fn['name'].lower() or 'connect' in fn['name'].lower():
            charters.append(_charter_template(
                fn['name'], 'Connection state machine',
                f'FD leak or stale state on error path (ASIL-{asil})', 60
            ))
        if cx > 8:
            charters.append(_charter_template(
                fn['name'], f'High-complexity paths (cx={cx})',
                'Untested execution paths due to deep nesting', 90
            ))
        if asil in ('C', 'D'):
            charters.append(_charter_template(
                fn['name'], 'Safety boundary conditions',
                f'ISO 26262 ASIL-{asil} boundary value violations', 120
            ))

        return charters

    def analyse(self, fn: dict, enriched: dict) -> dict:
        """Full checklist + error guessing analysis for one function."""
        items    = self.checklist_for_function(fn, enriched)
        guesses  = self.error_guesses_for_function(fn, enriched)
        charters = self.exploratory_charters(fn, enriched)

        result = {
            'fn_name':         fn['name'],
            'asil':            enriched.get('asil', 'unknown'),
            'checklist_items': len(items),
            'error_guesses':   len(guesses),
            'charters':        len(charters),
            'items':           items,
            'guesses':         guesses,
            'charter_list':    charters,
            'critical_items':  [i for i in items if i.get('severity') == 'CRITICAL'],
        }
        self._fn_results.append(result)
        return result

    def build_report(
        self, functions: list[dict], enriched_list: list[dict]
    ) -> dict:
        """Build full project-wide checklist report."""
        for fn, en in zip(functions, enriched_list):
            self.analyse(fn, en)

        all_items   = [i for r in self._fn_results for i in r['items']]
        all_guesses = [g for r in self._fn_results for g in r['guesses']]

        by_area = {}
        for item in all_items:
            a = item.get('area', 'General')
            by_area[a] = by_area.get(a, 0) + 1

        by_severity = {}
        for item in all_items:
            s = item.get('severity', 'MINOR')
            by_severity[s] = by_severity.get(s, 0) + 1

        critical_count = by_severity.get('CRITICAL', 0)

        return {
            'meta': {
                'date':    time.strftime('%Y-%m-%d'),
                'version': 'NexTest v4',
            },
            'summary': {
                'functions_analysed': len(self._fn_results),
                'total_checklist_items': len(all_items),
                'total_error_guesses':   len(all_guesses),
                'critical_items':        critical_count,
                'by_area':               by_area,
                'by_severity':           by_severity,
            },
            'master_checklists': ALL_CHECKLISTS,
            'error_guess_patterns': _ERROR_GUESS_PATTERNS,
            'few_hiccupps':         _FEW_HICCUPPS,
            'function_results':     self._fn_results[:20],  # first 20 for dashboard
        }

    def save(self, report: dict, output_path: str = 'checklists/checklist_report.json'):
        os.makedirs(os.path.dirname(output_path) or '.', exist_ok=True)
        with open(output_path, 'w', encoding='utf-8') as f:
            json.dump(report, f, indent=2)
        return output_path


import time   # used in build_report