"""
nextest_regression.py  —  Change Tracking & Regression Management
==================================================================
Tracks function-level changes across runs, flags regression candidates,
maintains a history of what changed and what tests were affected.

RESPONSIBILITIES:
  - Store a snapshot (hash) of each processed function per run
  - On next run, diff against previous snapshot → detect added/changed/deleted
  - Flag changed functions as regression candidates (need re-test)
  - Track which test entries in the DB may now be stale
  - Produce a regression impact report per run

ISTQB alignment:
  - Confirmation testing  → re-run tests after a defect fix
  - Regression testing    → re-run tests after change to confirm no side effects
  - Maintenance testing   → triggered by corrective / adaptive / perfective changes

DATABASE SCHEMA (nextest_feedback.db):
  fn_snapshots  — one row per function per run
  run_registry  — metadata for each pipeline run
  regression_candidates — functions flagged for re-test
"""

import sqlite3, hashlib, json, time, pathlib
from typing import Optional

# ─── Schema ────────────────────────────────────────────────────────────────────

_DDL = """
CREATE TABLE IF NOT EXISTS run_registry (
    run_id      TEXT PRIMARY KEY,
    timestamp   TEXT NOT NULL,
    source_file TEXT NOT NULL,
    fn_count    INTEGER DEFAULT 0,
    hit_rate    REAL    DEFAULT 0.0,
    notes       TEXT    DEFAULT ''
);

CREATE TABLE IF NOT EXISTS fn_snapshots (
    run_id      TEXT NOT NULL,
    fn_name     TEXT NOT NULL,
    source_file TEXT NOT NULL,
    body_hash   TEXT NOT NULL,       -- SHA-256 of normalised body
    complexity  INTEGER DEFAULT 0,
    asil        TEXT    DEFAULT 'unknown',
    timestamp   TEXT    NOT NULL,
    PRIMARY KEY (run_id, fn_name, source_file)
);

CREATE TABLE IF NOT EXISTS regression_candidates (
    id          INTEGER PRIMARY KEY AUTOINCREMENT,
    fn_name     TEXT NOT NULL,
    source_file TEXT NOT NULL,
    change_type TEXT NOT NULL,       -- ADDED | MODIFIED | DELETED
    prev_hash   TEXT,
    curr_hash   TEXT,
    detected_at TEXT NOT NULL,
    resolved    INTEGER DEFAULT 0,   -- 0=open, 1=resolved
    notes       TEXT DEFAULT ''
);

CREATE INDEX IF NOT EXISTS idx_snapshots_fn    ON fn_snapshots(fn_name);
CREATE INDEX IF NOT EXISTS idx_snapshots_file  ON fn_snapshots(source_file);
CREATE INDEX IF NOT EXISTS idx_regression_open ON regression_candidates(resolved);
"""

# ─── Maintenance trigger categories (ISTQB §6.3) ───────────────────────────────

MAINTENANCE_TRIGGERS = {
    'corrective':   'Defect fix detected — confirmation testing required',
    'adaptive':     'Environment change (interface/ASIL update) — regression testing required',
    'perfective':   'Performance or refactor change — regression testing recommended',
    'emergency':    'Emergency patch — expedited regression on ASIL-C/D only',
}


# ─── RegressionTracker ─────────────────────────────────────────────────────────

class RegressionTracker:
    """
    Manages function snapshots and regression detection across runs.

    Usage:
        tracker = RegressionTracker('db/nextest_feedback.db')
        run_id  = tracker.new_run('src/doip_socket.cpp', fn_count=25)
        tracker.snapshot(run_id, fn, normalised_body)
        diff    = tracker.diff_with_previous(run_id, 'src/doip_socket.cpp')
        tracker.close()
    """

    def __init__(self, db_path: str = 'db/nextest_feedback.db'):
        pathlib.Path(db_path).parent.mkdir(parents=True, exist_ok=True)
        self._conn = sqlite3.connect(db_path)
        self._conn.row_factory = sqlite3.Row
        self._conn.executescript(_DDL)
        self._conn.commit()

    # ── Run management ──────────────────────────────────────────────────────────

    def new_run(self, source_file: str, fn_count: int = 0,
                hit_rate: float = 0.0, notes: str = '') -> str:
        """Create a new run record and return its run_id."""
        run_id = f"run_{int(time.time() * 1000)}"
        self._conn.execute(
            "INSERT INTO run_registry VALUES (?,?,?,?,?,?)",
            (run_id, time.strftime('%Y-%m-%d %H:%M:%S'),
             source_file, fn_count, hit_rate, notes)
        )
        self._conn.commit()
        return run_id

    def update_run(self, run_id: str, fn_count: int, hit_rate: float):
        self._conn.execute(
            "UPDATE run_registry SET fn_count=?, hit_rate=? WHERE run_id=?",
            (fn_count, hit_rate, run_id)
        )
        self._conn.commit()

    # ── Snapshotting ────────────────────────────────────────────────────────────

    def snapshot(self, run_id: str, fn: dict, normalised_body: str,
                 complexity: int = 0, asil: str = 'unknown'):
        """Record a function snapshot for this run."""
        body_hash = hashlib.sha256(normalised_body.encode()).hexdigest()
        try:
            self._conn.execute(
                "INSERT OR REPLACE INTO fn_snapshots VALUES (?,?,?,?,?,?,?)",
                (run_id, fn['name'],
                 fn.get('source_file', 'unknown'),
                 body_hash, complexity, asil,
                 time.strftime('%Y-%m-%d %H:%M:%S'))
            )
            self._conn.commit()
        except sqlite3.Error:
            pass
        return body_hash

    # ── Diffing ─────────────────────────────────────────────────────────────────

    def diff_with_previous(self, current_run_id: str,
                           source_file: str) -> dict:
        """
        Compare current run snapshots with the most recent previous run
        for the same source file.

        Returns:
            {
              'added':    [fn_name, ...],
              'modified': [(fn_name, prev_hash, curr_hash), ...],
              'deleted':  [fn_name, ...],
              'unchanged': int,
              'maintenance_trigger': str | None
            }
        """
        # Find previous run for this file (excluding current)
        prev = self._conn.execute(
            """SELECT run_id FROM run_registry
               WHERE source_file=? AND run_id != ?
               ORDER BY timestamp DESC LIMIT 1""",
            (source_file, current_run_id)
        ).fetchone()

        if not prev:
            return {
                'added': [], 'modified': [], 'deleted': [],
                'unchanged': 0, 'maintenance_trigger': None,
                'first_run': True
            }

        prev_run_id = prev['run_id']

        # Current snapshot
        curr_rows = self._conn.execute(
            "SELECT fn_name, body_hash, complexity, asil "
            "FROM fn_snapshots WHERE run_id=? AND source_file=?",
            (current_run_id, source_file)
        ).fetchall()
        curr = {r['fn_name']: r for r in curr_rows}

        # Previous snapshot
        prev_rows = self._conn.execute(
            "SELECT fn_name, body_hash FROM fn_snapshots "
            "WHERE run_id=? AND source_file=?",
            (prev_run_id, source_file)
        ).fetchall()
        prev_map = {r['fn_name']: r['body_hash'] for r in prev_rows}

        added    = [n for n in curr if n not in prev_map]
        deleted  = [n for n in prev_map if n not in curr]
        modified = [
            (n, prev_map[n], curr[n]['body_hash'])
            for n in curr
            if n in prev_map and curr[n]['body_hash'] != prev_map[n]
        ]
        unchanged = len(curr) - len(added) - len(modified)

        # Determine maintenance trigger
        trigger = None
        if modified:
            # Check if any modified function is ASIL-C/D → emergency
            for fn_name, _, _ in modified:
                row = curr.get(fn_name)
                if row and row['asil'] in ('C', 'D'):
                    trigger = MAINTENANCE_TRIGGERS['emergency']
                    break
            if not trigger:
                trigger = MAINTENANCE_TRIGGERS['adaptive']
        elif added:
            trigger = MAINTENANCE_TRIGGERS['perfective']

        # Store regression candidates
        ts = time.strftime('%Y-%m-%d %H:%M:%S')
        for fn_name in added:
            self._store_candidate(fn_name, source_file, 'ADDED',
                                  None, curr[fn_name]['body_hash'], ts)
        for fn_name, ph, ch in modified:
            self._store_candidate(fn_name, source_file, 'MODIFIED', ph, ch, ts)
        for fn_name in deleted:
            self._store_candidate(fn_name, source_file, 'DELETED',
                                  prev_map[fn_name], None, ts)
        if added or modified or deleted:
            self._conn.commit()

        return {
            'added':    added,
            'modified': modified,
            'deleted':  deleted,
            'unchanged': unchanged,
            'maintenance_trigger': trigger,
            'first_run': False
        }

    def _store_candidate(self, fn_name, source_file, change_type,
                         prev_hash, curr_hash, ts):
        self._conn.execute(
            "INSERT INTO regression_candidates "
            "(fn_name,source_file,change_type,prev_hash,curr_hash,detected_at) "
            "VALUES (?,?,?,?,?,?)",
            (fn_name, source_file, change_type, prev_hash, curr_hash, ts)
        )

    # ── Reporting ───────────────────────────────────────────────────────────────

    def open_candidates(self) -> list:
        """Return all unresolved regression candidates."""
        rows = self._conn.execute(
            "SELECT fn_name, source_file, change_type, detected_at, notes "
            "FROM regression_candidates WHERE resolved=0 ORDER BY detected_at DESC"
        ).fetchall()
        return [dict(r) for r in rows]

    def resolve_candidate(self, fn_name: str, source_file: str, notes: str = ''):
        """Mark a regression candidate as resolved after re-testing."""
        self._conn.execute(
            "UPDATE regression_candidates SET resolved=1, notes=? "
            "WHERE fn_name=? AND source_file=? AND resolved=0",
            (notes, fn_name, source_file)
        )
        self._conn.commit()

    def run_history(self, source_file: str, limit: int = 10) -> list:
        """Return last N runs for a source file."""
        rows = self._conn.execute(
            "SELECT run_id, timestamp, fn_count, hit_rate, notes "
            "FROM run_registry WHERE source_file=? "
            "ORDER BY timestamp DESC LIMIT ?",
            (source_file, limit)
        ).fetchall()
        return [dict(r) for r in rows]

    def regression_summary(self) -> dict:
        """Summary for dashboard — counts by change type and resolution."""
        total  = self._conn.execute(
            "SELECT COUNT(*) FROM regression_candidates").fetchone()[0]
        open_  = self._conn.execute(
            "SELECT COUNT(*) FROM regression_candidates WHERE resolved=0").fetchone()[0]
        by_type = {}
        for row in self._conn.execute(
            "SELECT change_type, COUNT(*) as n FROM regression_candidates GROUP BY change_type"
        ).fetchall():
            by_type[row['change_type']] = row['n']
        return {'total': total, 'open': open_, 'resolved': total - open_, 'by_type': by_type}

    def close(self):
        self._conn.close()


# ─── Standalone test ───────────────────────────────────────────────────────────

if __name__ == '__main__':
    import tempfile, os
    with tempfile.TemporaryDirectory() as td:
        db = os.path.join(td, 'db', 'test.db')
        t  = RegressionTracker(db)

        # Simulate run 1
        r1 = t.new_run('src/doip_socket.cpp', fn_count=3)
        t.snapshot(r1, {'name': 'connect',    'source_file': 'src/doip_socket.cpp'}, 'double connect(){return 1;}', 5, 'B')
        t.snapshot(r1, {'name': 'disconnect', 'source_file': 'src/doip_socket.cpp'}, 'void disconnect(){}',         2, 'B')
        t.snapshot(r1, {'name': 'send',       'source_file': 'src/doip_socket.cpp'}, 'int send(void* buf){}',       7, 'B')

        # Simulate run 2 — connect body changed, receive added, disconnect deleted
        r2 = t.new_run('src/doip_socket.cpp', fn_count=3)
        t.snapshot(r2, {'name': 'connect', 'source_file': 'src/doip_socket.cpp'}, 'double connect(int retry){return retry;}', 6, 'B')
        t.snapshot(r2, {'name': 'send',    'source_file': 'src/doip_socket.cpp'}, 'int send(void* buf){}',                   7, 'B')
        t.snapshot(r2, {'name': 'receive', 'source_file': 'src/doip_socket.cpp'}, 'int receive(void* buf, int len){}',       16,'B')

        diff = t.diff_with_previous(r2, 'src/doip_socket.cpp')
        print("Diff result:", json.dumps(diff, indent=2))
        print("Open candidates:", t.open_candidates())
        print("Summary:", t.regression_summary())
        t.close()
