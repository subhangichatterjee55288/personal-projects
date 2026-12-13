"""
nextest_db.py  —  Database + Similarity Engine
================================================
Layer 1:  SHA-256 exact hash lookup in SQLite        (O(1), instant)
Layer 2:  FAISS dense vector similarity search       (~20ms per query)

FAISS and SQLite do different jobs and both are required:
  FAISS   → finds which stored function is most similar (returns index)
  SQLite  → retrieves the actual test code for that index (returns data)

Files produced (keep all three together):
  nextest_cache.db           — SQLite, all stored data
  nextest_cache.faiss        — FAISS index, float32 vectors only
  nextest_cache.hashmap.json — maps FAISS int index → fn_hash string

DEPENDENCIES:
  pip install faiss-cpu sentence-transformers numpy
"""

import hashlib, json, sqlite3, time
from pathlib import Path
from typing import Optional
from dataclasses import dataclass, field

import numpy as np
import faiss
from sentence_transformers import SentenceTransformer

from nextest_analyzer import normalise_body, estimate_complexity

# ─── Config ────────────────────────────────────────────────────────────────────

PATTERN_THRESHOLD = 0.82        # cosine similarity cutoff for Layer 2
EMBED_MODEL_NAME  = 'all-MiniLM-L6-v2'   # 80MB, CPU-only, ~20ms per function
EMBED_DIMENSIONS  = 384         # fixed by all-MiniLM-L6-v2


# ─── Result container ──────────────────────────────────────────────────────────

@dataclass
class CacheResult:
    hit:             bool
    match_type:      str           # "exact" | "pattern" | "miss"
    score:           float         # 1.0 exact, 0–1 pattern, 0 miss
    test_code:       Optional[str]
    source_fn:       Optional[str]
    model_used:      Optional[str]
    adapted:         bool  = False
    best_miss_score: float = 0.0   # highest score below threshold (Layer 3 context hint)
    notes:           str   = ''


# ─── FAISS wrapper ─────────────────────────────────────────────────────────────

class FAISSIndex:
    """
    Wraps faiss.IndexFlatIP (inner product on L2-normalised vectors = cosine).

    WHY IndexFlatIP not IndexFlatL2:
      Inner product on normalised vectors gives cosine similarity in 0–1 range,
      so the same PATTERN_THRESHOLD works without conversion.
      IndexFlatIP is exact search — no approximation — fine for <500K vectors.

    Hashmap maps FAISS integer indices → fn_hash strings, because
    FAISS only returns integer row indices, not any metadata.
    """

    def __init__(self):
        self.index   = faiss.IndexFlatIP(EMBED_DIMENSIONS)
        self.hashmap: list = []   # hashmap[faiss_int_idx] = fn_hash_string

    def add(self, fn_hash: str, vector: np.ndarray):
        if fn_hash in self.hashmap:
            return
        vec = vector.astype('float32').reshape(1, -1)
        faiss.normalize_L2(vec)
        self.index.add(vec)
        self.hashmap.append(fn_hash)

    def search(self, vector: np.ndarray, top_k: int = 5) -> list:
        """Returns [(fn_hash, cosine_score), ...] sorted descending."""
        if self.index.ntotal == 0:
            return []
        vec = vector.astype('float32').reshape(1, -1)
        faiss.normalize_L2(vec)
        k = min(top_k, self.index.ntotal)
        scores, indices = self.index.search(vec, k)
        return [
            (self.hashmap[int(idx)], float(score))
            for score, idx in zip(scores[0], indices[0])
            if idx >= 0
        ]

    def save(self, faiss_path: str, hashmap_path: str):
        faiss.write_index(self.index, faiss_path)
        Path(hashmap_path).write_text(json.dumps(self.hashmap))

    def load(self, faiss_path: str, hashmap_path: str) -> bool:
        if Path(faiss_path).exists() and Path(hashmap_path).exists():
            self.index   = faiss.read_index(faiss_path)
            self.hashmap = json.loads(Path(hashmap_path).read_text())
            return True
        return False


# ─── Main DB class ─────────────────────────────────────────────────────────────

class NexTestDB:
    """
    Used by seeder.py (writes) and nextest_autogen_v4.py (reads).

    SEEDER:
        db = NexTestDB('db/nextest_cache.db')
        db.store(fn, test_code, model='claude-sonnet-4-6', source='claude_api')

    RUNTIME:
        db = NexTestDB('db/nextest_cache.db')
        result = db.lookup(fn)
        if result.hit:
            print(result.test_code)    # no LLM needed
        else:
            # Layer 3: call LLM, then write back
            db.store(fn, llm_output, model='qwen3:8b', source='local_llm')
    """

    def __init__(self, db_path: str = 'db/nextest_cache.db'):
        self.db_path      = Path(db_path)
        self.faiss_path   = str(self.db_path.with_suffix('.faiss'))
        self.hashmap_path = str(self.db_path.with_suffix('.hashmap.json'))

        self.db_path.parent.mkdir(parents=True, exist_ok=True)

        self._conn  = sqlite3.connect(str(self.db_path))
        self._faiss = FAISSIndex()
        self._model = None   # lazy-loaded on first embed call

        self._init_schema()
        self._load_faiss()

    # ── Schema ────────────────────────────────────────────────────────────────

    def _init_schema(self):
        self._conn.executescript("""
            CREATE TABLE IF NOT EXISTS functions (
                fn_hash         TEXT PRIMARY KEY,
                fn_name         TEXT NOT NULL,
                ret_type        TEXT,
                param_count     INTEGER,
                complexity      INTEGER,
                asil            TEXT,
                body_normalised TEXT,
                test_code       TEXT NOT NULL,
                model_used      TEXT,
                source          TEXT,
                coverage_tags   TEXT,
                timestamp       REAL,
                hit_count       INTEGER DEFAULT 0
            );
            CREATE INDEX IF NOT EXISTS idx_name ON functions(fn_name);
            CREATE INDEX IF NOT EXISTS idx_asil ON functions(asil);
            CREATE INDEX IF NOT EXISTS idx_ret  ON functions(ret_type);
        """)
        self._conn.commit()

    # ── Embedding ─────────────────────────────────────────────────────────────

    def _get_model(self) -> SentenceTransformer:
        if self._model is None:
            print('  [DB] Loading embedding model (once per session)...')
            self._model = SentenceTransformer(EMBED_MODEL_NAME)
            print('  [DB] Ready')
        return self._model

    def _embed(self, text: str) -> np.ndarray:
        return self._get_model().encode(text, convert_to_numpy=True)

    # ── FAISS load/save ───────────────────────────────────────────────────────

    def _load_faiss(self):
        loaded = self._faiss.load(self.faiss_path, self.hashmap_path)
        n = self._faiss.index.ntotal if loaded else 0
        print(f'  [DB] FAISS index: {n} vectors')

    def _save_faiss(self):
        self._faiss.save(self.faiss_path, self.hashmap_path)

    # ── Lookup ────────────────────────────────────────────────────────────────

    def lookup(self, fn: dict) -> CacheResult:
        """
        Layer 1 then Layer 2.
        fn = {'name': str, 'ret_type': str, 'body': str}
        """
        body_norm = normalise_body(fn['body'])
        fn_hash   = hashlib.sha256(body_norm.encode()).hexdigest()

        # Layer 1 — exact hash in SQLite
        row = self._conn.execute(
            "SELECT test_code, model_used, fn_name FROM functions WHERE fn_hash=?",
            (fn_hash,)
        ).fetchone()
        if row:
            self._bump(fn_hash)
            return CacheResult(True, 'exact', 1.0, row[0], row[2], row[1])

        # Layer 2 — FAISS similarity
        vector     = self._embed(body_norm)
        candidates = self._faiss.search(vector, top_k=5)
        fn_ret     = fn.get('ret_type', '')
        best_miss  = 0.0

        for match_hash, score in candidates:
            best_miss = max(best_miss, score)
            if score < PATTERN_THRESHOLD:
                break

            row = self._conn.execute(
                "SELECT test_code, model_used, fn_name, ret_type "
                "FROM functions WHERE fn_hash=?", (match_hash,)
            ).fetchone()
            if not row:
                continue

            stored_test, model, stored_name, stored_ret = row

            # Reject if return type incompatible — different types need
            # different assert macros (ASSERT_NEAR vs ASSERT_TRUE etc.)
            if fn_ret and stored_ret and fn_ret != stored_ret:
                continue

            self._bump(match_hash)
            adapted = stored_test.replace(stored_name, fn['name'])
            return CacheResult(
                True, 'pattern', score, adapted,
                stored_name, model,
                adapted=(stored_name != fn['name']),
                best_miss_score=score,
                notes=f"Adapted from '{stored_name}' (cosine={score:.3f})"
            )

        return CacheResult(
            False, 'miss', 0.0, None, None, None,
            best_miss_score=best_miss
        )

    def _bump(self, fn_hash: str):
        self._conn.execute(
            "UPDATE functions SET hit_count=hit_count+1 WHERE fn_hash=?",
            (fn_hash,)
        )
        self._conn.commit()

    # ── Store ─────────────────────────────────────────────────────────────────

    def store(self, fn: dict, test_code: str,
              model: str = 'unknown', source: str = 'unknown',
              asil: str = 'unknown', coverage_tags: list = None):
        """Store function + tests in SQLite and add vector to FAISS."""
        body_norm   = normalise_body(fn['body'])
        fn_hash     = hashlib.sha256(body_norm.encode()).hexdigest()
        complexity  = estimate_complexity(fn['body'])
        param_count = fn['body'].count(',') + 1

        self._conn.execute("""
            INSERT OR REPLACE INTO functions
              (fn_hash, fn_name, ret_type, param_count, complexity, asil,
               body_normalised, test_code, model_used, source,
               coverage_tags, timestamp, hit_count)
            VALUES (?,?,?,?,?,?,?,?,?,?,?,?,
              COALESCE((SELECT hit_count FROM functions WHERE fn_hash=?), 0))
        """, (
            fn_hash, fn['name'], fn.get('ret_type', ''), param_count,
            complexity, asil, body_norm, test_code, model, source,
            json.dumps(coverage_tags or []), time.time(), fn_hash
        ))
        self._conn.commit()

        vector = self._embed(body_norm)
        self._faiss.add(fn_hash, vector)
        self._save_faiss()

    # ── Stats + export ────────────────────────────────────────────────────────

    def stats(self) -> dict:
        r = self._conn.execute(
            "SELECT COUNT(*), SUM(hit_count), AVG(complexity), "
            "MAX(complexity), SUM(CASE WHEN hit_count>0 THEN 1 END) "
            "FROM functions"
        ).fetchone()
        return {
            'total':          r[0] or 0,
            'total_hits':     r[1] or 0,
            'avg_complexity': round(r[2] or 0, 1),
            'max_complexity': r[3] or 0,
            'entries_used':   r[4] or 0,
            'faiss_vectors':  self._faiss.index.ntotal,
            'by_model': dict(self._conn.execute(
                "SELECT model_used, COUNT(*) FROM functions GROUP BY model_used"
            ).fetchall()),
            'by_asil': dict(self._conn.execute(
                "SELECT asil, COUNT(*) FROM functions GROUP BY asil"
            ).fetchall()),
        }

    def export_jsonl(self, path: str):
        rows = self._conn.execute(
            "SELECT fn_name, ret_type, body_normalised, test_code, "
            "model_used, asil, coverage_tags, complexity FROM functions"
        ).fetchall()
        with open(path, 'w') as f:
            for r in rows:
                f.write(json.dumps({
                    'fn_name': r[0], 'ret_type': r[1], 'body': r[2],
                    'test_code': r[3], 'model': r[4], 'asil': r[5],
                    'coverage_tags': json.loads(r[6] or '[]'),
                    'complexity': r[7]
                }) + '\n')
        print(f'  [DB] Exported {len(rows)} entries → {path}')

    def close(self):
        self._conn.close()
