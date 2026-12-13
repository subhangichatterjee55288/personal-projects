"""
nextest_risk.py — Risk Register (ISO 31000 + ISO 26262 aligned)
================================================================
Manages two risk categories:

  PROJECT RISKS  — schedule, resource, tooling, environment risks
  PRODUCT RISKS  — safety, functional, ASIL, regulatory risks

Risk score = Likelihood (1-5) × Impact (1-5) → 1-25
  1-4:   LOW     (monitor)
  5-9:   MEDIUM  (mitigate)
  10-14: HIGH    (mitigate urgently)
  15-25: CRITICAL (escalate immediately)

ISO 26262 linkage:
  ASIL-D functions with LOW coverage → CRITICAL risk auto-created
  Open CRITICAL defects → HIGH risk auto-created

Storage: SQLite table 'risks' in nextest_feedback.db

USAGE:
    from nextest_risk import RiskRegister
    rr = RiskRegister('db/nextest_feedback.db')
    rid = rr.add_risk(
        category='product',
        title='ASIL-D function receive() below 100% branch coverage',
        likelihood=4, impact=5,
        mitigation='Add MC/DC test suite, target 100% by Sprint 4',
        references={'fn': 'receive', 'asil': 'D'},
    )
    rr.update_risk(rid, likelihood=2, mitigation_status='IN_PROGRESS')
    rr.close()
"""

import sqlite3, json, time
from typing import Optional

# ─── Constants ────────────────────────────────────────────────────────────────

CATEGORIES        = ('project', 'product')
LIKELIHOOD_LABELS = {1:'Rare', 2:'Unlikely', 3:'Possible', 4:'Likely', 5:'Almost Certain'}
IMPACT_LABELS     = {1:'Negligible', 2:'Minor', 3:'Moderate', 4:'Major', 5:'Catastrophic'}
RISK_LEVELS       = [(1,4,'LOW'), (5,9,'MEDIUM'), (10,14,'HIGH'), (15,25,'CRITICAL')]
MIT_STATUSES      = ('OPEN', 'IN_PROGRESS', 'MITIGATED', 'ACCEPTED', 'CLOSED')

_DDL = """
CREATE TABLE IF NOT EXISTS risks (
    risk_id          INTEGER PRIMARY KEY AUTOINCREMENT,
    risk_ref         TEXT    UNIQUE,          -- NX-RISK-YYYYMMDD-NNN
    category         TEXT    NOT NULL,        -- project | product
    title            TEXT    NOT NULL,
    description      TEXT,
    likelihood       INTEGER NOT NULL CHECK(likelihood BETWEEN 1 AND 5),
    impact           INTEGER NOT NULL CHECK(impact     BETWEEN 1 AND 5),
    risk_score       INTEGER NOT NULL,        -- likelihood * impact
    risk_level       TEXT    NOT NULL,        -- LOW|MEDIUM|HIGH|CRITICAL
    mitigation       TEXT,
    mitigation_status TEXT   DEFAULT 'OPEN',
    residual_likelihood INTEGER,
    residual_impact     INTEGER,
    residual_score      INTEGER,
    owner            TEXT    DEFAULT 'Test Lead',
    date_identified  TEXT    NOT NULL,
    date_closed      TEXT,
    references_json  TEXT,
    history_json     TEXT,
    source           TEXT    DEFAULT 'manual'  -- manual | auto_coverage | auto_defect
);
"""

_DEFAULT_PROJECT_RISKS = [
    {
        'title':       'Ollama models not available on CI server',
        'description': 'CI pipeline cannot run LLM generation without Ollama installed',
        'likelihood':  3, 'impact': 3,
        'mitigation':  'Pre-seed DB with all source functions; CI only uses cache hits',
        'owner':       'DevOps',
    },
    {
        'title':       'Test generation time exceeds 10-minute CI budget',
        'description': 'Processing >500 functions with LLM fallback may exceed time gate',
        'likelihood':  3, 'impact': 2,
        'mitigation':  'Batch processing + cache-only mode for CI; LLM runs nightly',
        'owner':       'Test Lead',
    },
    {
        'title':       'FAISS index corruption on concurrent writes',
        'description': 'Multiple NexTest processes writing to same DB causes index corruption',
        'likelihood':  2, 'impact': 4,
        'mitigation':  'File lock guard in nextest_db.py; single writer pattern in CI',
        'owner':       'Dev',
    },
    {
        'title':       'gcov data unavailable (no compilation with -fprofile-arcs)',
        'description': 'Live coverage requires recompilation; project may not allow flags',
        'likelihood':  4, 'impact': 2,
        'mitigation':  'Static CFG estimates used; document limitation in reports',
        'owner':       'Test Lead',
    },
    {
        'title':       'Regulatory audit requires tool qualification (ISO 26262-8)',
        'description': 'NexTest is a test tool; automotive projects may require TÜV/tool qual.',
        'likelihood':  2, 'impact': 5,
        'mitigation':  'Document tool classification; apply COTS exemption where applicable',
        'owner':       'Safety Manager',
    },
]

_DEFAULT_PRODUCT_RISKS = [
    {
        'title':       'ASIL-D functions without 100% MC/DC coverage at release',
        'description': 'ISO 26262-6 mandates MC/DC for ASIL-D; gaps identified by NexTest',
        'likelihood':  3, 'impact': 5,
        'mitigation':  'MC/DC test suite required before sign-off; tracked in Sprint 4',
        'owner':       'Safety Engineer',
    },
    {
        'title':       'DoIP payload overflow (>65535 bytes) not tested',
        'description': 'BVA boundary at 65535/65536 bytes; buffer overflow risk in receive()',
        'likelihood':  2, 'impact': 5,
        'mitigation':  'BVA boundary tests auto-generated; fuzz testing planned Sprint 4',
        'owner':       'Test Lead',
    },
    {
        'title':       'Socket state machine transitions not fully covered',
        'description': 'ERROR→CLOSED transition not tested; may leave fd open',
        'likelihood':  3, 'impact': 4,
        'mitigation':  'State transition tests auto-generated; verify in integration test suite',
        'owner':       'Test Lead',
    },
    {
        'title':       'ASIL-unknown functions shipped without classification',
        'description': f'174 functions have ASIL=unknown in DB; may include safety-relevant code',
        'likelihood':  4, 'impact': 4,
        'mitigation':  'Manual ASIL classification of unknown entries before release',
        'owner':       'Safety Engineer',
    },
    {
        'title':       'Third-party Ollama model generates incorrect test assertions',
        'description': 'LLM may generate syntactically valid but semantically wrong EXPECT_ calls',
        'likelihood':  3, 'impact': 3,
        'mitigation':  'Compile validation + human review of LLM-generated tests',
        'owner':       'QA Lead',
    },
]


# ─── Helpers ──────────────────────────────────────────────────────────────────

def _score_to_level(score: int) -> str:
    for lo, hi, level in RISK_LEVELS:
        if lo <= score <= hi:
            return level
    return 'CRITICAL'


def _ts() -> str:
    return time.strftime('%Y-%m-%dT%H:%M:%S')


def _date() -> str:
    return time.strftime('%Y-%m-%d')


def _gen_ref(conn: sqlite3.Connection) -> str:
    date_part = time.strftime('%Y%m%d')
    prefix    = f'NX-RISK-{date_part}-'
    row = conn.execute(
        "SELECT COUNT(*) FROM risks WHERE risk_ref LIKE ?",
        (f'{prefix}%',)
    ).fetchone()
    n = (row[0] if row else 0) + 1
    return f'{prefix}{n:03d}'


# ─── RiskRegister ─────────────────────────────────────────────────────────────

class RiskRegister:
    def __init__(self, db_path: str = 'db/nextest_feedback.db'):
        self._path = db_path
        self._conn = sqlite3.connect(db_path)
        self._conn.row_factory = sqlite3.Row
        self._conn.executescript(_DDL)
        self._conn.commit()

    # ── Seed defaults ─────────────────────────────────────────────────────────

    def seed_defaults(self) -> int:
        """Seed the register with standard DoIP/NexTest risks if empty."""
        existing = self._conn.execute("SELECT COUNT(*) FROM risks").fetchone()[0]
        if existing > 0:
            return 0

        added = 0
        for r in _DEFAULT_PROJECT_RISKS:
            self.add_risk(category='project', source='auto_seed', **r)
            added += 1
        for r in _DEFAULT_PRODUCT_RISKS:
            self.add_risk(category='product', source='auto_seed', **r)
            added += 1
        return added

    # ── Add ───────────────────────────────────────────────────────────────────

    def add_risk(
        self,
        category:    str,
        title:       str,
        likelihood:  int,
        impact:      int,
        description: str  = '',
        mitigation:  str  = '',
        owner:       str  = 'Test Lead',
        references:  Optional[dict] = None,
        source:      str  = 'manual',
    ) -> int:
        if category not in CATEGORIES:
            raise ValueError(f'category must be one of {CATEGORIES}')
        if not (1 <= likelihood <= 5 and 1 <= impact <= 5):
            raise ValueError('likelihood and impact must be 1-5')

        score = likelihood * impact
        level = _score_to_level(score)
        ref   = _gen_ref(self._conn)
        hist  = [{'ts': _ts(), 'event': 'Risk identified', 'score': score}]

        self._conn.execute(
            """INSERT INTO risks
               (risk_ref, category, title, description,
                likelihood, impact, risk_score, risk_level,
                mitigation, owner, date_identified,
                references_json, history_json, source)
               VALUES (?,?,?,?,?,?,?,?,?,?,?,?,?,?)""",
            (ref, category, title[:120], description,
             likelihood, impact, score, level,
             mitigation, owner, _date(),
             json.dumps(references or {}),
             json.dumps(hist), source)
        )
        self._conn.commit()
        row = self._conn.execute(
            "SELECT risk_id FROM risks WHERE risk_ref=?", (ref,)
        ).fetchone()
        return row['risk_id']

    # ── Update ────────────────────────────────────────────────────────────────

    def update_risk(
        self,
        risk_id:           int,
        likelihood:        Optional[int] = None,
        impact:            Optional[int] = None,
        mitigation:        Optional[str] = None,
        mitigation_status: Optional[str] = None,
        owner:             Optional[str] = None,
        note:              str           = '',
    ) -> bool:
        row = self._conn.execute(
            "SELECT * FROM risks WHERE risk_id=?", (risk_id,)
        ).fetchone()
        if not row:
            return False

        new_l    = likelihood        or row['likelihood']
        new_i    = impact            or row['impact']
        new_mit  = mitigation        or row['mitigation']
        new_stat = (mitigation_status or row['mitigation_status']).upper()
        new_own  = owner             or row['owner']

        if new_stat not in MIT_STATUSES:
            raise ValueError(f'status must be one of {MIT_STATUSES}')

        new_score = new_l * new_i
        new_level = _score_to_level(new_score)

        hist = json.loads(row['history_json'] or '[]')
        hist.append({'ts': _ts(), 'event': f'Updated ({new_stat})',
                     'score': new_score, 'note': note})

        date_closed = _date() if new_stat in ('CLOSED', 'MITIGATED', 'ACCEPTED') else None

        self._conn.execute(
            """UPDATE risks
               SET likelihood=?, impact=?, risk_score=?, risk_level=?,
                   mitigation=?, mitigation_status=?, owner=?,
                   residual_likelihood=?, residual_impact=?,
                   residual_score=?, date_closed=?, history_json=?
               WHERE risk_id=?""",
            (new_l, new_i, new_score, new_level,
             new_mit, new_stat, new_own,
             new_l, new_i, new_score,
             date_closed, json.dumps(hist), risk_id)
        )
        self._conn.commit()
        return True

    # ── Auto-create from coverage/defect data ─────────────────────────────────

    def auto_create_from_coverage(self, gaps: list[dict]) -> int:
        """Create product risks for high-ASIL coverage gaps."""
        created = 0
        for gap in gaps:
            fn   = gap.get('fn_name', 'unknown')
            asil = gap.get('asil', 'unknown')
            if asil not in ('C', 'D'):
                continue
            # Avoid duplicates
            existing = self._conn.execute(
                "SELECT risk_id FROM risks WHERE title LIKE ? AND category='product'",
                (f'%coverage gap%{fn}%',)
            ).fetchone()
            if existing:
                continue

            self.add_risk(
                category   = 'product',
                title      = f'Coverage gap in ASIL-{asil} function: {fn}',
                description= f'Branch gap: {gap.get("branch_gap",0)}% '
                             f'| Statement gap: {gap.get("stmt_gap",0)}%',
                likelihood = 4 if asil == 'D' else 3,
                impact     = 5 if asil == 'D' else 4,
                mitigation = gap.get('action', 'Add targeted test cases'),
                owner      = 'Test Lead',
                references = {'fn': fn, 'asil': asil, 'type': 'coverage_gap'},
                source     = 'auto_coverage',
            )
            created += 1
        return created

    def auto_create_from_defects(self, defect_metrics: dict) -> int:
        """Create project risk if critical open defects exist."""
        created = 0
        critical_open = defect_metrics.get('critical_open', 0)
        if critical_open > 0:
            existing = self._conn.execute(
                "SELECT risk_id FROM risks WHERE title LIKE '%CRITICAL defects%'",
            ).fetchone()
            if not existing:
                self.add_risk(
                    category   = 'project',
                    title      = f'{critical_open} CRITICAL open defect(s) blocking release',
                    description= 'Auto-detected: CRITICAL severity defects remain open',
                    likelihood = 5,
                    impact     = 5,
                    mitigation = 'Resolve all CRITICAL defects before sprint review gate',
                    owner      = 'QA Lead',
                    source     = 'auto_defect',
                )
                created += 1
        return created

    # ── Query ─────────────────────────────────────────────────────────────────

    def list_risks(
        self,
        category:  Optional[str] = None,
        level:     Optional[str] = None,
        status:    Optional[str] = None,
        limit:     int           = 100,
    ) -> list[dict]:
        clauses, params = [], []
        if category: clauses.append('category=?');        params.append(category)
        if level:    clauses.append('risk_level=?');      params.append(level.upper())
        if status:   clauses.append('mitigation_status=?');params.append(status.upper())

        where = ('WHERE ' + ' AND '.join(clauses)) if clauses else ''
        rows  = self._conn.execute(
            f'SELECT * FROM risks {where} ORDER BY risk_score DESC LIMIT ?',
            params + [limit]
        ).fetchall()
        return [dict(r) for r in rows]

    def heatmap_data(self) -> list[dict]:
        """Return data for a 5×5 risk heatmap."""
        rows = self.list_risks(limit=1000)
        cells = {}
        for r in rows:
            key = (r['likelihood'], r['impact'])
            if key not in cells:
                cells[key] = []
            cells[key].append(r['risk_ref'])
        return [
            {'likelihood': k[0], 'impact': k[1],
             'count': len(v), 'refs': v[:3]}
            for k, v in cells.items()
        ]

    # ── Metrics ───────────────────────────────────────────────────────────────

    def metrics(self) -> dict:
        rows = self.list_risks(limit=10000)
        total = len(rows)

        by_level  = {'LOW': 0, 'MEDIUM': 0, 'HIGH': 0, 'CRITICAL': 0}
        by_cat    = {'project': 0, 'product': 0}
        open_high = 0

        for r in rows:
            by_level[r['risk_level']] = by_level.get(r['risk_level'], 0) + 1
            by_cat[r['category']]     = by_cat.get(r['category'],     0) + 1
            if r['risk_level'] in ('HIGH', 'CRITICAL') and \
               r['mitigation_status'] not in ('MITIGATED', 'CLOSED', 'ACCEPTED'):
                open_high += 1

        return {
            'total':         total,
            'by_level':      by_level,
            'by_category':   by_cat,
            'open_high_critical': open_high,
            'critical':      by_level.get('CRITICAL', 0),
            'heatmap':       self.heatmap_data(),
        }

    def report_card(self) -> dict:
        m = self.metrics()
        return {
            'report_type':        'Risk Summary (ISO 31000)',
            'date':               _date(),
            'total_risks':        m['total'],
            'critical':           m['critical'],
            'open_high_critical': m['open_high_critical'],
            'by_level':           m['by_level'],
            'by_category':        m['by_category'],
            'gate_pass':          m['critical'] == 0 and m['open_high_critical'] < 3,
            'gate_note':          'No CRITICAL risks open' if m['critical'] == 0
                                  else f'{m["critical"]} CRITICAL risk(s) — escalate',
            'heatmap':            m['heatmap'],
        }

    # ── Lifecycle ─────────────────────────────────────────────────────────────

    def close(self):
        self._conn.close()