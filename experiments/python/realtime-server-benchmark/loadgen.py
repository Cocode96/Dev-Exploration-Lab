"""Open-loop arrival schedule; bounded local queue never slows the target clock."""
import argparse
import asyncio
import collections
import gzip
import json
import math
import time
import threading
from pathlib import Path

import psutil
from websockets.asyncio.client import connect
from protocol import pack, high_resolution_timer


def percentile(values, p):
    if not values:
        return None
    values = sorted(values)
    pos = (len(values) - 1) * p / 100
    lo = int(pos)
    return values[lo] + (values[min(lo + 1, len(values) - 1)] - values[lo]) * (pos - lo)


async def run(a):
    high_resolution_timer()
    psutil.Process().cpu_affinity(a.cpus)
    start, end = a.start + a.warmup, a.start + a.warmup + a.duration
    result = collections.Counter()
    statuses = collections.Counter()
    samples = {key: [] for key in ("rtt_ms", "scheduled_latency_ms", "schedule_lag_ms",
                                   "snapshot_interval_ms", "snapshot_gap_excess_ms", "snapshot_delivery_ms", "connect_ms")}
    pending = {}
    queues = {}
    sockets = {}
    tasks = []
    closing = False
    # CPython 3.13 time.sleep uses a Windows high-resolution waitable timer.
    # Wake the event loop from a thread instead of relying on idle IOCP timer rounding.
    wake = asyncio.Event()
    wake_stop = threading.Event()
    loop = asyncio.get_running_loop()

    def clock_waker():
        while not wake_stop.is_set():
            time.sleep(.001)
            if not wake_stop.is_set():
                loop.call_soon_threadsafe(wake.set)

    waker = threading.Thread(target=clock_waker, daemon=True)
    waker.start()

    async def reader(pid, ws):
        last_time = last_tick = None
        try:
            async for raw in ws:
                now = time.perf_counter()
                if start <= now < end:
                    result["rx_bytes"] += len(raw)
                try:
                    msg = json.loads(raw)
                    if msg[0] == "ack":
                        if len(raw) != 128:
                            result["protocol_errors"] += 1
                        item = pending.pop((pid, msg[1]), None)
                        if item is not None:
                            sent, due, measured = item
                            if measured:
                                rtt = (now - sent) * 1000
                                samples["rtt_ms"].append(rtt)
                                samples["scheduled_latency_ms"].append((now - due) * 1000)
                                result["completed"] += 1
                                result["completed_in_window"] += int(now < end)
                                result["late_responses"] += int(rtt > a.timeout * 1000)
                                statuses[str(msg[2])] += 1
                    elif msg[0] == "state":
                        if len(raw) != 128 + 64 * len(msg[3]):
                            result["protocol_errors"] += 1
                        if start <= now < end:
                            result["snapshots"] += 1
                            samples["snapshot_delivery_ms"].append(now * 1000 - msg[4] / 1000)
                            if last_time is not None and last_time >= start:
                                interval = (now - last_time) * 1000
                                samples["snapshot_interval_ms"].append(interval)
                                samples["snapshot_gap_excess_ms"].append(max(0, interval - 100))
                                result["snapshot_tick_gaps"] += max(0, msg[1] - last_tick - 1)
                        last_time, last_tick = now, msg[1]
                    else:
                        result["protocol_errors"] += 1
                except (ValueError, IndexError, TypeError):
                    result["protocol_errors"] += 1
        except Exception:
            pass
        finally:
            if not closing:
                result["disconnects"] += 1

    async def sender(pid, ws, q):
        try:
            while True:
                seq, due, measured = await q.get()
                now = time.perf_counter()
                if now >= end and measured:
                    result["unsent_at_end"] += 1
                    continue
                step = seq - 1
                cycle, phase = divmod(step, a.rate * 2)
                if a.scenario == "echo":
                    msg = [seq, 0, 0, 0, 0, 0]
                elif phase == 0:
                    msg = [seq, 2, 0, 0, 0, cycle + 1]
                elif phase in (math.ceil(a.rate * .7), math.ceil(a.rate * .7) + 1):
                    msg = [seq, 3, 0, 0, 0, cycle + 1]
                else:
                    msg = [seq, 1, 25 if step % 2 else -25, 0, 50, 0]
                data = pack(msg, 128)
                pending[(pid, seq)] = (now, due, measured)
                await ws.send(data)
                if measured:
                    result["sent"] += 1
                    result["tx_bytes"] += len(data)
                    samples["schedule_lag_ms"].append(max(0, (now - due) * 1000))
        except asyncio.CancelledError:
            raise
        except Exception:
            result["send_errors"] += 1

    semaphore = asyncio.Semaphore(32)

    async def open_one(pid):
        before = time.perf_counter()
        try:
            async with semaphore:
                ws = await connect(f"ws://127.0.0.1:8765/ws?pid={pid}&room={pid // a.room_size}&scenario={a.scenario}",
                                   compression=None, ping_interval=None, max_size=2**20, max_queue=32,
                                   open_timeout=10, close_timeout=.3, proxy=None)
            sockets[pid] = ws
            queues[pid] = asyncio.Queue(64)
            result["connected"] += 1
            samples["connect_ms"].append((time.perf_counter() - before) * 1000)
            tasks.extend([asyncio.create_task(reader(pid, ws)), asyncio.create_task(sender(pid, ws, queues[pid]))])
        except Exception:
            result["connect_errors"] += 1

    await asyncio.gather(*(open_one(pid) for pid in range(a.clients)))
    result["setup_overrun_ms"] = max(0, (time.perf_counter() - a.start) * 1000)
    total = int((a.warmup + a.duration) * a.clients * a.rate)
    target_rate = a.clients * a.rate
    slot = 0
    while slot < total:
        now = time.perf_counter()
        if now >= end:
            break
        due = a.start + slot / target_rate
        if now < due:
            await wake.wait()
            wake.clear()
            continue
        # Catch up to the original absolute schedule; never wait for responses.
        limit = min(total, int((now - a.start) * target_rate) + 1, slot + 512)
        while slot < limit:
            due = a.start + slot / target_rate
            measured = due >= start
            pid, seq = slot % a.clients, slot // a.clients + 1
            q = queues.get(pid)
            if q is not None:
                try:
                    q.put_nowait((seq, due, measured))
                except asyncio.QueueFull:
                    if measured:
                        result["local_queue_drops"] += 1
            elif measured:
                result["unconnected_inputs"] += 1
            slot += 1
        await asyncio.sleep(0)
    await asyncio.sleep(max(0, end - time.perf_counter()))
    # Drain replies for a fixed timeout; no new measured traffic after end.
    for t in tasks[1::2]:
        t.cancel()
    await asyncio.sleep(a.timeout)
    # A send that raises was not confirmed as transmitted. Do not count its pending
    # entry as an additional missing response; it is already in send_errors/not_sent.
    result["missing"] = result["sent"] - result["completed"]
    if result["missing"] < 0:
        raise RuntimeError("ACK count exceeds confirmed sends; ambiguous send outcome")
    result["timeout_count"] = result["missing"] + result["late_responses"]
    result["target_inputs"] = a.clients * a.rate * a.duration
    result["target_rate"] = target_rate
    result["not_sent"] = result["target_inputs"] - result["sent"]
    closing = True
    wake_stop.set()
    waker.join(timeout=1)
    for t in tasks:
        t.cancel()
    await asyncio.gather(*tasks, return_exceptions=True)
    await asyncio.gather(*(ws.close() for ws in sockets.values()), return_exceptions=True)
    for key in ("connected", "connect_errors", "disconnects", "send_errors", "protocol_errors", "sent",
                "completed", "completed_in_window", "snapshots", "rx_bytes", "tx_bytes", "late_responses",
                "snapshot_tick_gaps", "local_queue_drops", "unsent_at_end"):
        result.setdefault(key, 0)
    for key, values in samples.items():
        for p in (50, 95, 99):
            result[f"{key}_p{p}"] = percentile(values, p)
    result["statuses"] = dict(statuses)
    result["config"] = vars(a)
    Path(a.output).write_text(json.dumps(dict(result), indent=2), encoding="utf-8")
    with gzip.open(a.output + ".samples.json.gz", "wt", encoding="utf-8") as f:
        json.dump(samples, f)


if __name__ == "__main__":
    p = argparse.ArgumentParser()
    p.add_argument("--clients", type=int, required=True)
    p.add_argument("--rate", type=int, required=True)
    p.add_argument("--room-size", type=int, required=True)
    p.add_argument("--scenario", choices=["echo", "game"], required=True)
    p.add_argument("--start", type=float, required=True)
    p.add_argument("--warmup", type=float, default=3)
    p.add_argument("--duration", type=float, default=8)
    p.add_argument("--timeout", type=float, default=2)
    p.add_argument("--cpus", type=int, nargs="+", default=[4, 5, 6, 7])
    p.add_argument("--output", required=True)
    asyncio.run(run(p.parse_args()))
