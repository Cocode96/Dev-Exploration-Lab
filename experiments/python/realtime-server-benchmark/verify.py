import asyncio
import base64
import json
import random
import subprocess
import tempfile
from pathlib import Path

from websockets.asyncio.client import connect
from protocol import Player, pack
from runner import ROOT, start_server, stop_owned, http
import time


def deterministic(out):
    p = Player(0)
    trace, responses = [], []

    def step(now, value, code=None, phase=None, catches=None):
        response = p.handle(value, now)
        msg = json.loads(response)
        assert len(response) == 128
        if code is not None:
            assert msg[2] == code, (value, msg, code)
        if phase is not None:
            assert msg[5] == phase, (value, msg, phase)
        if catches is not None:
            assert msg[7] == catches
        trace.append(dict(now=now, input=value))
        responses.append(response)

    step(0, [1, 0, 0, 0, 0, 0], 0)
    step(0, [2, 1, 250, 0, 50, 0], 0)
    step(0, [3, 1, 251, 0, 50, 0], 3)
    step(0, [4, 1, 0, 0, 0, 0], 3)
    step(0, [5, 2, 0, 0, 0, 1], 0, 1)
    step(0, [6, 2, 0, 0, 0, 2], 6, 1)
    step(499, [7, 0, 0, 0, 0, 0], 0, 1)
    step(500, [8, 0, 0, 0, 0, 0], 0, 2)
    step(1000, [9, 3, 0, 0, 0, 1], 0, 3, 1)
    step(1001, [9, 3, 0, 0, 0, 1], 0, 3, 1)
    step(1001, [10, 3, 0, 0, 0, 1], 5, 3, 1)
    step(1001, [11, 2, 0, 0, 0, 2], 0, 1)
    step(2002, [12, 3, 0, 0, 0, 2], 5, 4, 1)
    step(2003, [13, 2, 0, 0, 0, 3], 0, 1)
    step(2100, [14, 3, 0, 0, 0, 3], 7, 4, 1)
    step(2101, [15, 2, 0, 0, 0, 3], 5)
    step(2101, [0, 0, 0, 0, 0, 0], 2)
    step(2101, [16, 99, 0, 0, 0, 0], 8)
    for seq in range(17, 27):
        step(2200, [seq, 1, 1000, 0, 200, 0], 0 if seq < 26 else 4)
    for invalid in (None, {}, [], [True, 0, 0, 0, 0, 0], [1.0, 0, 0, 0, 0, 0],
                    [1000001, 0, 0, 0, 0, 0], [1, "0", 0, 0, 0, 0]):
        step(2300, invalid, 1)
    rng = random.Random(1204)
    for seq in range(27, 527):
        step(3000 + seq * 13, [seq, rng.randrange(10), rng.randint(-1200, 1200),
                               rng.randint(-1200, 1200), rng.randint(-1, 250), rng.randrange(30)])
    step(15000, [1, 0, 0, 0, 0, 0], 2)  # evicted sequence is rejected
    trace_path = out / "rule-trace.json"
    trace_path.write_text(json.dumps(trace, indent=2))
    result = subprocess.check_output([str(ROOT / "publish/BenchServer.exe"), "--replay", str(trace_path)], text=True)
    other = [base64.b64decode(line) for line in result.splitlines()]
    assert responses == other, next(((i, a, b) for i, (a, b) in enumerate(zip(responses, other)) if a != b), "length mismatch")
    return len(trace)


async def network_trace():
    outputs = []
    async with connect("ws://127.0.0.1:8765/ws?pid=0&room=0&scenario=game", compression=None, proxy=None) as ws:
        async with connect("ws://127.0.0.1:8765/ws?pid=1&room=0&scenario=game", compression=None, proxy=None) as peer:
            async def request(value):
                await ws.send(pack(value, 128))
                while True:
                    raw = await asyncio.wait_for(ws.recv(), 3)
                    if json.loads(raw)[0] == "ack":
                        outputs.append(base64.b64encode(raw).decode())
                        return
            await request([1, 1, 100, 0, 50, 0])
            await request([2, 2, 0, 0, 0, 1])
            await asyncio.sleep(.65)
            await request([3, 3, 0, 0, 0, 1])
            await request([3, 3, 0, 0, 0, 1])
            await request([4, 3, 0, 0, 0, 1])
            await request([5, 1, 999, 0, 50, 0])
            await request([6, 2, 0, 0, 0, 2])
            await asyncio.sleep(1.1)
            await request([7, 3, 0, 0, 0, 2])
            # Peer must observe both players and the final state. Ignore only nondeterministic tick index.
            while True:
                raw = await asyncio.wait_for(peer.recv(), 3)
                msg = json.loads(raw)
                if msg[0] == "state" and msg[3][0] == [0, 100, 0, 4, 2, 1]:
                    assert len(raw) == 256
                    assert msg[3][1] == [1, 0, 0, 0, 0, 0]
                    msg[1] = 0
                    msg[4] = 0
                    outputs.append(msg)
                    break
    return outputs


def main(output=None):
    out = Path(output or ROOT / "reports/reference/2026-11-20/validation")
    out.mkdir(parents=True, exist_ok=True)
    count = deterministic(out)
    traces = {}
    for variant in ("fastapi", "csharp"):
        folder = out / variant
        folder.mkdir(exist_ok=True)
        p, _ = start_server(variant, folder)
        try:
            for _ in range(10):
                t0 = time.perf_counter()
                server_clock = http("clock")
                t1 = time.perf_counter()
                assert t0 <= server_clock <= t1, (variant, t0, server_clock, t1)
            traces[variant] = asyncio.run(network_trace())
        finally:
            stop_owned(p)
    assert traces["fastapi"] == traces["csharp"], traces
    result = dict(deterministic_cases=count, byte_identical=True, network_ack_pairs=8,
                  two_player_snapshot_equal=True, clock_bracket_checks=20, network_traces=traces)
    (out / "validation.json").write_text(json.dumps(result, indent=2))
    print(json.dumps({k: v for k, v in result.items() if k != "network_traces"}), flush=True)


if __name__ == "__main__":
    import sys
    main(sys.argv[1] if len(sys.argv) > 1 else None)
