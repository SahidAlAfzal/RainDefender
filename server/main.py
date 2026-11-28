import asyncio
import logging
import os
import socket
import sqlite3
from contextlib import asynccontextmanager, closing
from datetime import datetime, timezone
from pathlib import Path
from typing import Annotated, Literal

from fastapi import FastAPI, WebSocket, WebSocketDisconnect
from fastapi.middleware.cors import CORSMiddleware
from fastapi.staticfiles import StaticFiles
from pydantic import BaseModel, Field, StringConstraints

HERE = Path(__file__).resolve().parent
DATABASE = Path(os.getenv("DB_PATH", "rain_defender.db"))
Platform = Literal["PC", "MOB"]
Name = Annotated[str, StringConstraints(strip_whitespace=True, min_length=1, max_length=32)]
Points = Annotated[int, Field(strict=True, ge=0, le=2_147_483_647)]
ORDER = "total_points DESC, player_name COLLATE NOCASE, player_name, platform"
clients: set[WebSocket] = set()
broadcast_lock = asyncio.Lock()


class Score(BaseModel):
    player_name: Name
    platform: Platform
    total_stars: Annotated[int, Field(strict=True, ge=0, le=12)]
    story_score: Points
    endless_best: Points


def utc_now():
    return datetime.now(timezone.utc).isoformat(timespec="microseconds")


def database():
    DATABASE.parent.mkdir(parents=True, exist_ok=True)
    db = sqlite3.connect(DATABASE)
    db.row_factory = sqlite3.Row
    return db


def initialize():
    with closing(database()) as db, db:
        db.executescript("""
            CREATE TABLE IF NOT EXISTS players (
                player_name TEXT NOT NULL, platform TEXT NOT NULL,
                total_stars INTEGER NOT NULL, story_score INTEGER NOT NULL, endless_best INTEGER NOT NULL,
                total_points INTEGER GENERATED ALWAYS AS (story_score+endless_best+total_stars*500) STORED,
                updated_at TEXT NOT NULL, PRIMARY KEY(player_name,platform));
            CREATE TABLE IF NOT EXISTS chat (
                id INTEGER PRIMARY KEY, sender TEXT NOT NULL, platform TEXT NOT NULL,
                text TEXT NOT NULL, timestamp TEXT NOT NULL);
        """)
        db.execute("BEGIN IMMEDIATE")
        if not db.execute("SELECT 1 FROM players LIMIT 1").fetchone():
            db.executemany("INSERT INTO players VALUES (?,?,?,?,?,?)", [
                (*r, utc_now()) for r in [
                    ("Juniper", "MOB", 7, 4000, 200), ("Northwind", "PC", 3, 1700, 150),
                    ("Bracken", "MOB", 1, 670, 50)]])


@asynccontextmanager
async def lifespan(app):
    initialize()
    with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as route:
        try:
            route.connect(("192.0.2.1", 9))  # Route lookup only; sends no packets.
            host = route.getsockname()[0]
        except OSError:
            host = socket.gethostname()
    port = os.getenv("PORT", "8000")
    logging.getLogger("uvicorn.error").info("Rain Defender URL: http://%s:%s", host, port)
    yield


app = FastAPI(lifespan=lifespan)
app.add_middleware(CORSMiddleware, allow_origins=["*"], allow_methods=["*"], allow_headers=["*"])
assets = HERE.parent / "assets"
if assets.is_dir():
    app.mount("/assets", StaticFiles(directory=assets), name="assets")


async def broadcast(event):
    async with broadcast_lock:
        while True:
            if event["type"] == "presence":
                event = {"type": "presence", "online": len(clients)}
            peers = tuple(clients)
            results = await asyncio.gather(*(asyncio.wait_for(ws.send_json(event), 2) for ws in peers),
                                           return_exceptions=True)
            failed = {ws for ws, result in zip(peers, results) if isinstance(result, BaseException)}
            if not failed:
                return
            clients.difference_update(failed)
            event = {"type": "presence", "online": len(clients)}


def board(db):
    return [dict(row, rank=i) for i, row in enumerate(
        db.execute(f"SELECT * FROM players ORDER BY {ORDER} LIMIT 30"), start=1)]


@app.get("/health")
async def health():
    return {"status": "ok", "online": len(clients)}


@app.get("/api/leaderboard")
def leaderboard():
    with closing(database()) as db:
        return {"entries": board(db)}


@app.post("/api/score")
async def submit(score: Score):
    with closing(database()) as db, db:
        db.execute("""INSERT INTO players VALUES (?,?,?,?,?,?)
            ON CONFLICT(player_name,platform) DO UPDATE SET
                total_stars=max(total_stars,excluded.total_stars),
                story_score=max(story_score,excluded.story_score),
                endless_best=max(endless_best,excluded.endless_best), updated_at=excluded.updated_at""",
            (score.player_name, score.platform, score.total_stars, score.story_score, score.endless_best, utc_now()))
        entries = board(db)
        rank = db.execute(f"""SELECT rank FROM
            (SELECT player_name,platform,row_number() OVER (ORDER BY {ORDER}) AS rank FROM players)
            WHERE player_name=? AND platform=?""", (score.player_name, score.platform)).fetchone()[0]
    await broadcast({"type": "leaderboard_update"})
    return {"entries": entries, "rank": rank}


@app.get("/api/chat/history")
def history():
    with closing(database()) as db:
        messages = db.execute("SELECT * FROM (SELECT * FROM chat ORDER BY id DESC LIMIT 40) ORDER BY id")
        return {"messages": [dict(row) for row in messages]}


@app.websocket("/ws/chat")
async def chat(ws: WebSocket, player: Name, platform: Platform):
    await ws.accept()
    clients.add(ws)
    try:
        await broadcast({"type": "presence", "online": len(clients)})
        while ws in clients:
            try:
                data = await ws.receive_json()
            except (ValueError, KeyError, UnicodeError):
                continue
            if not isinstance(data, dict) or data.get("type") != "chat":
                continue
            text = data.get("text")
            if not isinstance(text, str) or not 1 <= len(text.strip()) <= 200:
                continue
            message = dict(sender=player, platform=platform, text=text.strip(), timestamp=utc_now())
            with closing(database()) as db, db:
                cursor = db.execute("INSERT INTO chat(sender,platform,text,timestamp) VALUES "
                                    "(:sender,:platform,:text,:timestamp)", message)
                message["id"] = cursor.lastrowid
            await broadcast({"type": "chat", **message})
    except WebSocketDisconnect:
        pass
    finally:
        clients.discard(ws)
        await broadcast({"type": "presence", "online": len(clients)})

# Keep API, WebSocket and shared sprite routes ahead of the mobile site.
mobile_dist = HERE.parent / "mobile_client" / "dist"
if mobile_dist.is_dir():
    app.mount("/", StaticFiles(directory=mobile_dist, html=True), name="mobile")
else:
    @app.get("/")
    async def service():
        return {"service": "Rain Defender API", "status": "ok"}
