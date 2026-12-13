"""
nextest_defect.py — Defect / Anomaly Log (ISO/IEC/IEEE 29119-3)
================================================================
Implements a full anomaly report following IEEE 29119-3 templates:
  - Title with short summary
  - Date of anomaly
  - Identification of test object
  - Expected vs actual results
  - Severity to fix
  - Priority
  - Status of defect
  - References (test case ID, function, ASIL)

Storage: SQLite table 'defects' in nextest_feedback.db

SEVERITY scale (ISO 26262 aligned):
  CRITICAL  — Safety function failure, data loss, system crash
  MAJOR     — Incorrect result, wrong state, ASIL violation
  MODERATE  — Performance degradation, resource leak
  MINOR     — Cosmetic, log wording, non-safety output mismatch
  TRIVIAL   — Typo, whitespace, docs

PRIORITY scale:
  P1  — Fix immediately (blocker, ASIL-C/D)
  P2  — Fix in current sprint
  P3  — Fix in next sprint
  P4  — Fix when time permits
  P5  — Won't fix / deferred

STATUS: OPEN → IN_PROGRESS → RESOLVED → VERIFIED → CLOSED | DEFERRED | WONT_FIX

USAGE:
    from nextest_defect import DefectLog
    dl = DefectLog('db/nextest_feedback.db')
    did = dl.log_defect(
        title='receive() returns -1 on valid 1500-byte payload',
        test_object='doip_socket.cpp::receive',
        expected='Returns payload length (1500)',
        actual='Returns -1 (ENOBUFS)',
        severity='MAJOR',
        priority='P1',
        references={'test_case': 'TcpSocketTest.receive_BVA_1500', 'asil': 'B'},
    )
    dl.update_status(did, 'IN_PROGRESS', 'Investigating buffer allocation')
    dl.close()
"""

import sqlite3, json, time, re
from typing import Optional


# ─── Constants ────────────────────────────────────────────────────────────────

SEVERITIES = ('CRITICAL', 'MAJOR', 'MODERATE', 'MINOR', 'TRIVIAL')
PRIORITIES  = ('P1', 'P2', 'P3', 'P4', 'P5')
STATUSES    = ('OPEN', 'IN_PROGRESS', 'RESOLVED', 'VERIFIED', 'CLOSED',
               'DEFERRED', 'WONT_FIX')

_DDL = """
CREATE TABLE IF NOT EXISTS defects (
    defect_id       INTEGER PRIMARY KEY AUTOINCREMENT,
    defect_ref      TEXT    UNIQUE,          -- NX-DEF-YYYYMMDD-NNN
    title           TEXT    NOT NULL,
    date_found      TEXT    NOT NULL,        -- ISO 8601
    date_resolved   TEXT,
    test_object     TEXT    NOT NULL,        -- file::function
    expected        TEXT    NOT NULL,
    actual          TEXT    NOT NULL,
    severity        TEXT    NOT NULL,
    priority        TEXT    NOT NULL,
    status          TEXT    NOT NULL DEFAULT 'OPEN',
    references_json TEXT,                    -- JSON dict
    history_json    TEXT,                    -- JSON list of status changes
    notes           TEXT,
    reported_by     TEXT    DEFAULT 'NexTest',
    assigned_to     TEXT
);

CREATE TABLE IF NOT EXISTS defect_metrics_cache (
    id         INTEGER PRIMARY KEY,
    computed   TEXT,
    metrics_json TEXT
);
"""


def _ts() -> str:
    return time.strftime('%Y-%m-%dT%H:%M:%S')


def _date() -> str:
    return time.strftime('%Y-%m-%d')


def _gen_ref(db_conn: sqlite3.Connection) -> str:
    """Generate a unique defect reference like NX-DEF-20260520-001."""
    date_part = time.strftime('%Y%m%d')
    prefix    = f'NX-DEF-{date_part}-'
    row = db_conn.execute(
        "SELECT COUNT(*) FROM defects WHERE defect_ref LIKE ?",
        (f'{prefix}%',)
    ).fetchone()
    n = (row[0] if row else 0) + 1
    return f'{prefix}{n:03d}'


# ─── DefectLog ────────────────────────────────────────────────────────────────

class DefectLog:
    def __init__(self, db_path: str = 'db/nextest_feedback.db'):
        self._path = db_path
        self._conn = sqlite3.connect(db_path)
        self._conn.row_factory = sqlite3.Row
        self._conn.executescript(_DDL)
        self._conn.commit()

    # ── Create ────────────────────────────────────────────────────────────────

    def log_defect(
        self,
        title:       str,
        test_object: str,
        expected:    str,
        actual:      str,
        severity:    str  = 'MAJOR',
        priority:    str  = 'P2',
        references:  Optional[dict] = None,
        notes:       str  = '',
        reported_by: str  = 'NexTest',
    ) -> int:
        """
        Log a new defect. Returns the defect_id (integer).

        Parameters mirror IEEE 29119-3 anomaly report fields:
          title       : Short summary (≤120 chars)
          test_object : 'file::function' or 'module::class'
          expected    : What should happen
          actual      : What actually happened
          severity    : CRITICAL | MAJOR | MODERATE | MINOR | TRIVIAL
          priority    : P1 … P5
          references  : {'test_case': 'X', 'asil': 'B', 'req': 'REQ-001'}
          notes       : Free-form additional context
        """
        severity = severity.upper()
        priority = priority.upper()

        if severity not in SEVERITIES:
            raise ValueError(f'severity must be one of {SEVERITIES}')
        if priority not in PRIORITIES:
            raise ValueError(f'priority must be one of {PRIORITIES}')

        ref  = _gen_ref(self._conn)
        hist = [{'ts': _ts(), 'status': 'OPEN', 'note': 'Defect logged by NexTest'}]

        self._conn.execute(
            """INSERT INTO defects
               (defect_ref, title, date_found, test_object,
                expected, actual, severity, priority, status,
                references_json, history_json, notes, reported_by)
               VALUES (?,?,?,?,?,?,?,?,?,?,?,?,?)""",
            (ref, title[:120], _date(), test_object,
             expected, actual, severity, priority, 'OPEN',
             json.dumps(references or {}),
             json.dumps(hist),
             notes, reported_by)
        )
        self._conn.commit()
        row = self._conn.execute(
            "SELECT defect_id FROM defects WHERE defect_ref=?", (ref,)
        ).fetchone()
        return row['defect_id']

    # ── Update ────────────────────────────────────────────────────────────────

    def update_status(
        self,
        defect_id: int,
        new_status: str,
        note: str = '',
        assigned_to: str = None,
    ) -> bool:
        new_status = new_status.upper()
        if new_status not in STATUSES:
            raise ValueError(f'status must be one of {STATUSES}')

        row = self._conn.execute(
            "SELECT history_json, status FROM defects WHERE defect_id=?",
            (defect_id,)
        ).fetchone()
        if not row:
            return False

        hist = json.loads(row['history_json'] or '[]')
        hist.append({'ts': _ts(), 'status': new_status, 'note': note})

        date_res = _date() if new_status in ('RESOLVED', 'CLOSED', 'WONT_FIX') else None

        self._conn.execute(
            """UPDATE defects
               SET status=?, history_json=?, date_resolved=?,
                   assigned_to=COALESCE(?,assigned_to)
               WHERE defect_id=?""",
            (new_status, json.dumps(hist), date_res, assigned_to, defect_id)
        )
        self._conn.commit()
        return True

    # ── Query ─────────────────────────────────────────────────────────────────

    def get_defect(self, defect_id: int) -> Optional[dict]:
        row = self._conn.execute(
            "SELECT * FROM defects WHERE defect_id=?", (defect_id,)
        ).fetchone()
        return dict(row) if row else None

    def list_defects(
        self,
        status:   Optional[str] = None,
        severity: Optional[str] = None,
        priority: Optional[str] = None,
        limit:    int            = 100,
    ) -> list[dict]:
        clauses = []
        params  = []
        if status:
            clauses.append('status=?');   params.append(status.upper())
        if severity:
            clauses.append('severity=?'); params.append(severity.upper())
        if priority:
            clauses.append('priority=?'); params.append(priority.upper())

        where = ('WHERE ' + ' AND '.join(clauses)) if clauses else ''
        rows  = self._conn.execute(
            f'SELECT * FROM defects {where} ORDER BY defect_id DESC LIMIT ?',
            params + [limit]
        ).fetchall()
        return [dict(r) for r in rows]

    def open_defects(self, limit: int = 50) -> list[dict]:
        return self.list_defects(status='OPEN', limit=limit)

    # ── Metrics ───────────────────────────────────────────────────────────────

    def metrics(self) -> dict:
        """
        Compute defect metrics following ISO/IEC/IEEE 29119-3:
        - Defect density (total/functions)
        - By severity, priority, status
        - Mean time to resolve (open→resolved)
        - Defect removal efficiency (closed / (closed+open))
        """
        rows = self.list_defects(limit=10000)

        total    = len(rows)
        by_sev   = {s: 0 for s in SEVERITIES}
        by_pri   = {p: 0 for p in PRIORITIES}
        by_stat  = {s: 0 for s in STATUSES}
        resolve_days = []

        for r in rows:
            by_sev[r['severity']] = by_sev.get(r['severity'], 0) + 1
            by_pri[r['priority']] = by_pri.get(r['priority'], 0) + 1
            by_stat[r['status']]  = by_stat.get(r['status'],  0) + 1
            if r['date_found'] and r['date_resolved']:
                try:
                    from datetime import date
                    d0 = date.fromisoformat(r['date_found'])
                    d1 = date.fromisoformat(r['date_resolved'])
                    resolve_days.append((d1 - d0).days)
                except Exception:
                    pass

        closed = by_stat.get('CLOSED', 0) + by_stat.get('RESOLVED', 0)
        open_  = by_stat.get('OPEN', 0)
        dre    = round(closed / (closed + open_) * 100, 1) if (closed + open_) else 0.0
        mttr   = round(sum(resolve_days) / len(resolve_days), 1) if resolve_days else None

        return {
            'total':                    total,
            'by_severity':              by_sev,
            'by_priority':              by_pri,
            'by_status':                by_stat,
            'open':                     open_,
            'closed':                   closed,
            'defect_removal_efficiency':dre,
            'mean_time_to_resolve_days':mttr,
            'critical_open':            by_sev.get('CRITICAL', 0)
                                        if by_stat.get('OPEN', 0) else 0,
        }

    # ── 29119-3 Report Card ───────────────────────────────────────────────────

    def report_card(self, total_functions: int = 1) -> dict:
        """
        Build a 29119-3 test completion report excerpt for defects.
        """
        m = self.metrics()
        return {
            'report_type':    'Defect Summary (ISO/IEC/IEEE 29119-3)',
            'date':           _date(),
            'total_defects':  m['total'],
            'defect_density': round(m['total'] / max(total_functions, 1), 3),
            'open':           m['open'],
            'dre_pct':        m['defect_removal_efficiency'],
            'mttr_days':      m['mean_time_to_resolve_days'],
            'critical_open':  m['critical_open'],
            'by_severity':    m['by_severity'],
            'by_priority':    m['by_priority'],
            'by_status':      m['by_status'],
            'gate_pass':      m['critical_open'] == 0 and m['open'] < 5,
            'gate_note':      'No CRITICAL open defects, <5 open' if m['critical_open'] == 0
                              else f'{m["critical_open"]} CRITICAL defect(s) block release',
        }

    # ── Auto-log from runner failures ─────────────────────────────────────────

    def auto_log_compile_failure(
        self,
        fn_name:    str,
        source_file:str,
        error_msg:  str,
        asil:       str = 'unknown',
    ) -> int:
        """Automatically log a defect when a generated test fails to compile."""
        return self.log_defect(
            title       = f'Compile failure in generated test for {fn_name}',
            test_object = f'{source_file}::{fn_name}',
            expected    = 'Generated test compiles without errors',
            actual      = f'g++ error: {error_msg[:200]}',
            severity    = 'MAJOR' if asil in ('C', 'D') else 'MODERATE',
            priority    = 'P1'    if asil in ('C', 'D') else 'P2',
            references  = {'fn': fn_name, 'asil': asil, 'type': 'compile_failure'},
            notes       = 'Auto-logged by nextest_defect.auto_log_compile_failure',
        )

    def auto_log_coverage_gap(
        self,
        fn_name: str,
        gap_pct: float,
        asil:    str,
        kind:    str = 'branch',
    ) -> int:
        """Automatically log a defect when coverage is below the ASIL target."""
        target = {'A': 50, 'B': 75, 'C': 90, 'D': 100}.get(asil, 60)
        current = max(0, target - gap_pct)
        return self.log_defect(
            title       = f'{kind.title()} coverage gap: {fn_name} ({current:.0f}% vs target {target}%)',
            test_object = fn_name,
            expected    = f'{target}% {kind} coverage (ASIL-{asil} target)',
            actual      = f'{current:.0f}% estimated {kind} coverage',
            severity    = 'MAJOR'    if asil in ('C', 'D') else 'MODERATE',
            priority    = 'P1'       if asil == 'D' else 'P2',
            references  = {'fn': fn_name, 'asil': asil, 'type': 'coverage_gap',
                           'gap_pct': gap_pct},
            notes       = f'Auto-logged by nextest_coverage. Add {math.ceil(gap_pct/10)} tests.',
        )

    # ── Lifecycle ─────────────────────────────────────────────────────────────

    def close(self):
        self._conn.close()


# ─── Standalone: print defect table ──────────────────────────────────────────

def print_defect_table(dl: DefectLog, status: str = None):
    rows = dl.list_defects(status=status, limit=30)
    if not rows:
        print('  No defects found.')
        return
    hdr = f'{"Ref":<22} {"Sev":<10} {"Pri":<4} {"Stat":<12} {"Title":<50}'
    print(hdr)
    print('-' * len(hdr))
    for r in rows:
        print(f'{r["defect_ref"]:<22} {r["severity"]:<10} '
              f'{r["priority"]:<4} {r["status"]:<12} '
              f'{r["title"][:50]}')


import math  # used in auto_log_coverage_gap