import os
import sqlite3
from pathlib import Path
from typing import List
from fastapi import FastAPI
from fastapi.responses import FileResponse
from fastapi.staticfiles import StaticFiles
from pydantic import BaseModel

BASE_DIR = Path(__file__).resolve().parent
STATIC_DIR = BASE_DIR / "static"
DB_PATH = Path("/tmp/bipodnet.db") if os.environ.get("VERCEL") else BASE_DIR / "bipodnet.db"

app = FastAPI(title="BIPODNET Relief Sync API")
app.mount("/static", StaticFiles(directory=str(STATIC_DIR)), name="static")


def get_conn():
    conn = sqlite3.connect(DB_PATH)
    conn.execute("""
        CREATE TABLE IF NOT EXISTS alerts (
            id TEXT PRIMARY KEY,
            src_node INTEGER NOT NULL,
            alert_type INTEGER NOT NULL,
            hops INTEGER NOT NULL,
            water_pct INTEGER NOT NULL,
            rssi INTEGER NOT NULL,
            status TEXT NOT NULL,
            created_at INTEGER NOT NULL,
            updated_at INTEGER NOT NULL,
            lang TEXT DEFAULT 'as'
        )
    """)
    return conn


class AlertItem(BaseModel):
    id: str
    src_node: int
    alert_type: int
    hops: int
    water_pct: int
    rssi: int
    status: str
    created_at: int
    updated_at: int
    lang: str = "as"


class SyncPayload(BaseModel):
    alerts: List[AlertItem]


@app.get("/")
def serve_index():
    return FileResponse(STATIC_DIR / "index.html")


@app.get("/sw.js")
def serve_sw():
    return FileResponse(STATIC_DIR / "sw.js", media_type="application/javascript")


@app.get("/manifest.json")
def serve_manifest():
    return FileResponse(STATIC_DIR / "manifest.json", media_type="application/manifest+json")


@app.post("/api/sync")
def sync_alerts(payload: SyncPayload):
    synced_ids = []
    with get_conn() as conn:
        for a in payload.alerts:
            conn.execute("""
                INSERT INTO alerts (id, src_node, alert_type, hops, water_pct, rssi, status, created_at, updated_at, lang)
                VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?)
                ON CONFLICT(id) DO UPDATE SET
                    status = excluded.status,
                    updated_at = MAX(alerts.updated_at, excluded.updated_at)
            """, (a.id, a.src_node, a.alert_type, a.hops, a.water_pct, a.rssi, a.status, a.created_at, a.updated_at, a.lang))
            synced_ids.append(a.id)
        conn.commit()
    return {"ok": True, "synced_ids": synced_ids}


@app.get("/api/metrics")
def get_metrics():
    with get_conn() as conn:
        conn.row_factory = sqlite3.Row
        rows = conn.execute("SELECT * FROM alerts ORDER BY created_at DESC LIMIT 50").fetchall()
        total = len(rows)
        active = sum(1 for r in rows if r["status"] == "ACTIVE")
        rescued = sum(1 for r in rows if r["status"] in ("DISPATCHED", "RESCUED"))
        multi_hop = sum(1 for r in rows if r["hops"] >= 2)
        avg_hops = round(sum(r["hops"] for r in rows) / total, 2) if total else 0
        avg_rssi = round(sum(r["rssi"] for r in rows) / total, 1) if total else 0
    return {
        "total_sos": total,
        "active_sos": active,
        "responded": rescued,
        "multi_hop_count": multi_hop,
        "avg_hops": avg_hops,
        "avg_rssi": avg_rssi,
        "recent": [dict(r) for r in rows[:10]],
    }