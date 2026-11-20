"""Runs one server at a time, owns only its own subprocesses, preserves raw observations."""
import argparse
import csv
import importlib.metadata
import hashlib
import json
import os
import platform
import socket
import statistics
import subprocess
import sys
import time
import urllib.request
from pathlib import Path

import psutil
from loadgen import percentile

ROOT = Path(__file__).resolve().parent
SERVER_CPUS = [2, 3]
GEN_CPUS = [4, 5, 6, 7]


def http(path):
    with urllib.request.urlopen("http://127.0.0.1:8765/" + path, timeout=10) as r:
        return json.load(r)


def tree(pid):
    p = psutil.Process(pid)
    return [p] + p.children(recursive=True)


def stop_owned(p):
    if p is None:
        return
    try:
        processes = tree(p.pid)
    except psutil.NoSuchProcess:
        processes = []
    for child in reversed(processes):
        try:
            child.terminate()
        except psutil.NoSuchProcess:
            pass
    psutil.wait_procs(processes, timeout=3)
    p.wait(timeout=5)


def start_server(variant, directory):
    # Refuse an occupied port; never kill an unknown listener.
    with socket.socket() as s:
        try:
            s.bind(("127.0.0.1", 8765))
        except OSError as exc:
            raise RuntimeError("Port 8765 is occupied; no existing process was stopped") from exc
    cmd = [sys.executable, "server.py"] if variant == "fastapi" else [str(ROOT / "publish/BenchServer.exe")]
    env = dict(os.environ, DOTNET_PROCESSOR_COUNT="2", ASPNETCORE_ENVIRONMENT="Production", PYTHONHASHSEED="0")
    log = open(directory / "server.log", "w", encoding="utf-8")
    p = subprocess.Popen(cmd, cwd=ROOT, env=env, stdout=log, stderr=subprocess.STDOUT)
    log.close()
    try:
        for child in tree(p.pid):
            child.cpu_affinity(SERVER_CPUS)
        for _ in range(200):
            if p.poll() is not None:
                raise RuntimeError(f"Server exited: {directory / 'server.log'}")
            try:
                http("metrics")
                return p, cmd
            except (OSError, ValueError):
                time.sleep(.05)
        raise RuntimeError("Server startup timed out")
    except BaseException:
        stop_owned(p)
        raise


def usage(pid, cpus):
    total_cpu = rss = threads = 0
    processes = tree(pid)
    for p in processes:
        if p.cpu_affinity() != cpus:
            p.cpu_affinity(cpus)
        t = p.cpu_times()
        total_cpu += t.user + t.system
        rss += p.memory_info().rss
        threads += p.num_threads()
    return dict(cpu_seconds=total_cpu, rss_mb=rss / 2**20, threads=threads,
                processes=len(processes), pids=[p.pid for p in processes], affinity=cpus)


def one(variant, case, directory, warmup=3, duration=8):
    directory.mkdir(parents=True, exist_ok=False)
    server = generator = None
    try:
        server, server_cmd = start_server(variant, directory)
        # Enough time for localhost connection ramp before the fixed warmup starts.
        start = time.perf_counter() + 3
        cmd = [sys.executable, "loadgen.py", "--clients", str(case["clients"]),
               "--rate", str(case["rate"]), "--room-size", str(case["room_size"]),
               "--scenario", case["scenario"], "--start", str(start),
               "--warmup", str(warmup), "--duration", str(duration),
               "--output", str(directory / "loadgen.json")]
        with open(directory / "loadgen.log", "w", encoding="utf-8") as log:
            generator = subprocess.Popen(cmd, cwd=ROOT, stdout=log, stderr=subprocess.STDOUT)
        for child in tree(generator.pid):
            child.cpu_affinity(GEN_CPUS)
        records = []
        previous = None
        before = after = None
        measure_start, measure_end = start + warmup, start + warmup + duration
        deadline = measure_end + 25
        psutil.cpu_percent(percpu=True)
        while generator.poll() is None:
            now = time.perf_counter()
            if now > deadline:
                raise RuntimeError("Generator did not finish within deadline")
            if before is None and now >= measure_start:
                before = {"at": now, "metrics": http("metrics")}
            if after is None and now >= measure_end:
                after = {"at": now, "metrics": http("metrics")}
            try:
                record = {"at": now, "server": usage(server.pid, SERVER_CPUS),
                          "generator": usage(generator.pid, GEN_CPUS),
                          "host_cpu_per_core": psutil.cpu_percent(percpu=True),
                          "available_memory_mb": psutil.virtual_memory().available / 2**20}
            except (psutil.NoSuchProcess, psutil.AccessDenied):
                if now >= measure_end and (directory / "loadgen.json").exists():
                    break  # Windows can deny process handles during normal teardown.
                raise
            if previous:
                dt = now - previous["at"]
                for role in ("server", "generator"):
                    record[role]["cpu_pct_one_core"] = max(0, (record[role]["cpu_seconds"] - previous[role]["cpu_seconds"]) / dt * 100)
            records.append(record)
            previous = record
            time.sleep(.25)
        if generator.wait(timeout=5) != 0:
            raise RuntimeError(f"Generator failed: {directory / 'loadgen.log'}")
        ticks = http("ticks")
        final = http("metrics")
        row = json.loads((directory / "loadgen.json").read_text())
        row.update(case, variant=variant, duration_s=duration, warmup_s=warmup,
                   server_command=server_cmd, generator_command=cmd,
                   server_cpus=SERVER_CPUS, generator_cpus=GEN_CPUS)
        active = [r for r in records if measure_start <= r["at"] < measure_end]
        for role in ("server", "generator"):
            for key in ("cpu_pct_one_core", "rss_mb", "threads", "processes"):
                vals = [r[role][key] for r in active if key in r[role]]
                row[f"{role}_{key}_mean"] = statistics.mean(vals) if vals else None
                row[f"{role}_{key}_max"] = max(vals) if vals else None
        active_ticks = [r for r in ticks if measure_start <= r[0] < measure_end]
        row["tick_lag_ms_p95"] = percentile([r[1] for r in active_ticks], 95)
        row["tick_lag_ms_max"] = max((r[1] for r in active_ticks), default=None)
        row["server_skipped_ticks"] = sum(r[2] for r in active_ticks)
        row["server_ticks"] = len(active_ticks)
        for key in ("inputs", "ack_enqueued", "snapshot_enqueued", "queue_overflow", "rx_bytes", "tx_bytes"):
            row["server_" + key] = after["metrics"][key] - before["metrics"][key]
        row["server_counter_window_s"] = after["at"] - before["at"]
        row["sent_rate"] = row["sent"] / duration
        row["completed_rate"] = row["completed_in_window"] / duration
        row["connection_success_pct"] = row["connected"] / case["clients"] * 100
        row["timeout_pct"] = row["timeout_count"] / max(1, row["sent"]) * 100
        row["error_pct"] = (row["protocol_errors"] + row["send_errors"]) / max(1, row["sent"]) * 100
        row["not_sent_pct"] = row["not_sent"] / row["target_inputs"] * 100
        row["generator_suspect"] = (row["not_sent_pct"] > 1 or (row["schedule_lag_ms_p95"] or 0) > 10
                                    or row["generator_cpu_pct_one_core_mean"] > 85 or row["setup_overrun_ms"] > 0)
        row["rtt_p95_under_10ms"] = row["rtt_ms_p95"] is not None and row["rtt_ms_p95"] < 10
        (directory / "telemetry.json").write_text(json.dumps(dict(samples=records, ticks=ticks,
                    before=before, after=after, final=final), indent=2), encoding="utf-8")
        (directory / "result.json").write_text(json.dumps(row, indent=2), encoding="utf-8")
        return row
    finally:
        stop_owned(generator)
        stop_owned(server)


def environment():
    return dict(platform=platform.platform(), python=sys.version, cpu_count=psutil.cpu_count(),
                memory_bytes=psutil.virtual_memory().total, available_memory_bytes=psutil.virtual_memory().available,
                packages={d.metadata["Name"]: d.version for d in importlib.metadata.distributions()},
                dotnet=subprocess.check_output(["dotnet", "--info"], text=True, encoding="utf-8", errors="replace"),
                power_plan=subprocess.check_output(["powercfg", "/getactivescheme"], text=True, errors="replace"),
                server_cpus=SERVER_CPUS, generator_cpus=GEN_CPUS,
                timer_request_ms=1,
                source_sha256={str(p.relative_to(ROOT)):hashlib.sha256(p.read_bytes()).hexdigest()
                               for p in list(ROOT.glob('*.py')) + list((ROOT/'csharp').glob('*.cs'))},
                note="Affinity is placement, not exclusive CPU reservation. User programs remain running.")


def save_table(rows, path):
    scalar = [{k: v for k, v in r.items() if not isinstance(v, (dict, list))} for r in rows]
    keys = list(dict.fromkeys(k for r in scalar for k in r))
    with path.open("w", newline="", encoding="utf-8") as f:
        w = csv.DictWriter(f, fieldnames=keys)
        w.writeheader()
        w.writerows(scalar)


def main():
    p = argparse.ArgumentParser()
    p.add_argument("mode", choices=["pilot", "matrix"])
    p.add_argument("--output", required=True)
    p.add_argument("--max-clients", type=int, default=256)
    p.add_argument("--duration", type=int, default=8)
    p.add_argument("--warmup", type=int, default=3)
    p.add_argument("--pilot-clients", type=int, nargs="+", default=[64, 256, 512])
    p.add_argument("--scenarios", nargs="+", choices=["echo", "game"], default=["echo", "game"])
    a = p.parse_args()
    out = Path(a.output).resolve()
    out.mkdir(parents=True, exist_ok=True)
    (out / "environment.json").write_text(json.dumps(environment(), indent=2), encoding="utf-8")
    cases = []
    if a.mode == "pilot":
        for scenario in a.scenarios:
            for n in a.pilot_clients:
                cases.append(dict(scenario=scenario, clients=n, rate=20, room_size=32, axis="pilot"))
        repeats = 1
    else:
        nmax = a.max_clients
        for scenario in a.scenarios:
            for n in sorted(set((16, 64, nmax // 2, nmax))):
                cases.append(dict(scenario=scenario, clients=n, rate=10, room_size=8, axis="clients"))
            for rate in (30, 60):
                cases.append(dict(scenario=scenario, clients=64, rate=rate, room_size=8, axis="rate"))
            for size in (1, 32, 128):
                cases.append(dict(scenario=scenario, clients=128, rate=10, room_size=size, axis="room"))
            cases.append(dict(scenario=scenario, clients=256, rate=20, room_size=32, axis="stress"))
        repeats = 3
    plan = []
    for repeat in range(repeats):
        for i, case in enumerate(cases):
            order = ("fastapi", "csharp") if (repeat + i) % 2 == 0 else ("csharp", "fastapi")
            for variant in order:
                plan.append(dict(**case, variant=variant, repeat=repeat + 1))
    (out / "plan.json").write_text(json.dumps(plan, indent=2))
    rows = []
    for i, item in enumerate(plan):
        case = {k: v for k, v in item.items() if k != "variant"}
        directory = out / f"{i:03d}_{item['variant']}_{case['scenario']}_n{case['clients']}_r{case['rate']}_room{case['room_size']}_rep{case['repeat']}"
        row = one(item["variant"], case, directory, a.warmup, a.duration)
        row["run_directory"] = directory.name
        rows.append(row)
        save_table(rows, out / "runs.csv")
        print(f"{i+1}/{len(plan)} {directory.name}: p95={row['rtt_ms_p95']:.2f}ms send={row['sent_rate']:.0f}/{row['target_rate']} genlag={row['schedule_lag_ms_p95']:.2f}ms suspect={row['generator_suspect']}", flush=True)


if __name__ == "__main__":
    main()
