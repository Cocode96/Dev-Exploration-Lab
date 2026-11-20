import asyncio
import contextlib
import json
import time
from contextlib import asynccontextmanager

from fastapi import FastAPI, WebSocket
from protocol import Player, pack, TICK_MS, QUEUE_SIZE, high_resolution_timer

rooms = {}
tick_samples = []
metrics = dict(inputs=0, ack_enqueued=0, snapshot_enqueued=0, queue_overflow=0,
               rx_bytes=0, tx_bytes=0, ticks=0, skipped_ticks=0,
               tick_lag_sum_ms=0.0, tick_lag_max_ms=0.0, connections=0)


def now_ms():
    return time.perf_counter() * 1000


def enqueue(client, data, kind):
    try:
        client[2].put_nowait(data)
        metrics[kind] += 1
    except asyncio.QueueFull:
        metrics["queue_overflow"] += 1
        client[3].set()


async def ticker():
    due = now_ms() + TICK_MS
    tick = 0
    while True:
        await asyncio.sleep(max(0, (due - now_ms()) / 1000))
        now = now_ms()
        lag = max(0, now - due)
        skipped = int(lag // TICK_MS)
        tick += skipped + 1
        due += (skipped + 1) * TICK_MS
        metrics["ticks"] += 1
        metrics["skipped_ticks"] += skipped
        metrics["tick_lag_sum_ms"] += lag
        metrics["tick_lag_max_ms"] = max(metrics["tick_lag_max_ms"], lag)
        tick_samples.append([now / 1000, lag, skipped])
        for rid, room in list(rooms.items()):
            players = sorted(room.values(), key=lambda c: c[0].pid)
            if not players:
                continue
            for c in players:
                c[0].advance(now)
            payload = pack(["state", tick, rid, [c[0].row() for c in players], int(now * 1000)], 128 + 64 * len(players))
            for c in players:
                enqueue(c, payload, "snapshot_enqueued")


@asynccontextmanager
async def lifespan(app):
    task = asyncio.create_task(ticker())
    yield
    task.cancel()
    with contextlib.suppress(asyncio.CancelledError):
        await task


app = FastAPI(lifespan=lifespan)


@app.get("/metrics")
async def get_metrics():
    return metrics


@app.get("/ticks")
async def get_ticks():
    return tick_samples


@app.get("/clock")
async def get_clock():
    return now_ms() / 1000


@app.websocket("/ws")
async def websocket(ws: WebSocket, pid: int, room: int, scenario: str):
    await ws.accept()
    p = Player(pid)
    q = asyncio.Queue(QUEUE_SIZE)
    overflow = asyncio.Event()
    client = (p, ws, q, overflow)
    if scenario == "game":
        rooms.setdefault(room, {})[pid] = client
    metrics["connections"] += 1

    async def writer():
        while True:
            data = await q.get()
            await ws.send_bytes(data)
            metrics["tx_bytes"] += len(data)

    async def reader():
        while True:
            data = await ws.receive_bytes()
            metrics["inputs"] += 1
            metrics["rx_bytes"] += len(data)
            try:
                obj = json.loads(data) if len(data) == 128 else None
            except (ValueError, UnicodeDecodeError):
                obj = None
            enqueue(client, p.handle(obj, now_ms()), "ack_enqueued")

    tasks = [asyncio.create_task(writer()), asyncio.create_task(reader()), asyncio.create_task(overflow.wait())]
    try:
        await asyncio.wait(tasks, return_when=asyncio.FIRST_COMPLETED)
    finally:
        for t in tasks:
            t.cancel()
        await asyncio.gather(*tasks, return_exceptions=True)
        if scenario == "game":
            rooms[room].pop(pid, None)
            if not rooms[room]:
                del rooms[room]
        with contextlib.suppress(Exception):
            await ws.close()


if __name__ == "__main__":
    high_resolution_timer()
    import uvicorn
    uvicorn.run(app, host="127.0.0.1", port=8765, workers=1, loop="asyncio", http="h11",
                ws="websockets", ws_max_size=128, ws_max_queue=32,
                ws_per_message_deflate=False, ws_ping_interval=None,
                access_log=False, log_level="error")
