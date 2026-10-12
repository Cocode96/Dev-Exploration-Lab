"""Convert legacy console or current renderer CSV output into runner metrics.

This adapter does not change the C++ executable. It runs the existing program,
selects either its "separate" or "combined" result, and prints JSON using the
protocol understood by run_experiment.py.
"""

from __future__ import annotations

import argparse
import csv
import json
import math
import re
import subprocess
import sys
import time
from pathlib import Path


RESULT_PATTERN = re.compile(
    r"^(separate|combined)\s+"
    r"files=(\d+)\s+"
    r"load_us=([0-9.]+)\s+"
    r"total_switch_us=([0-9.]+)$",
    re.MULTILINE,
)


def parse_arguments() -> argparse.Namespace:
    parser = argparse.ArgumentParser()
    parser.add_argument("--executable", required=True, type=Path)
    parser.add_argument("--mode", required=True, choices=("separate", "combined"))
    parser.add_argument("--format", choices=("legacy", "runtime"), default="legacy")
    parser.add_argument("--backend", type=int, choices=(11, 12), default=11)
    return parser.parse_args()


def read_results(stdout: str) -> dict[str, dict[str, int | float]]:
    """Turn the two result lines into a dictionary indexed by architecture."""

    results: dict[str, dict[str, int | float]] = {}
    for match in RESULT_PATTERN.finditer(stdout):
        mode, file_bytes, load_us, total_switch_us = match.groups()
        results[mode] = {
            "dll_bytes": int(file_bytes),
            "load_us": float(load_us),
            "total_switch_us": float(total_switch_us),
        }
    return results


def main() -> int:
    arguments = parse_arguments()
    executable = arguments.executable.resolve()
    if not executable.is_file():
        print(f"Executable not found: {executable}", file=sys.stderr)
        return 1

    command = [str(executable)]
    if arguments.format == "runtime":
        command += ["--benchmark", "--test=3", "--iterations=6", "--warmup=2", "--effects=128"]
    startup = None
    if sys.platform == "win32":
        startup = subprocess.STARTUPINFO()
        startup.dwFlags |= subprocess.STARTF_USESHOWWINDOW
        startup.wShowWindow = 0
    started = time.time_ns()
    completed = subprocess.run(
        command,
        cwd=executable.parent,
        capture_output=True,
        text=True,
        encoding="utf-8",
        errors="replace",
        check=False,
        timeout=60,
        creationflags=subprocess.CREATE_NO_WINDOW if sys.platform == "win32" else 0,
        startupinfo=startup,
    )
    if completed.returncode != 0:
        print(completed.stderr, file=sys.stderr)
        return completed.returncode

    if arguments.format == "runtime":
        report = executable.parent / "reports/renderer_benchmark.csv"
        if not report.is_file() or report.stat().st_mtime_ns < started:
            raise RuntimeError("The renderer did not produce a fresh benchmark CSV")
        with report.open(encoding="utf-8", newline="") as file:
            rows = list(csv.DictReader(file))
        layout = "0" if arguments.mode == "combined" else "1"
        selected = [r for r in rows if r["layout"] == layout and int(r["backend"]) == arguments.backend]
        if len(selected) != 1 or int(selected[0]["samples"]) != 6:
            raise RuntimeError("The renderer CSV is incomplete for the requested layout/backend")
        row = selected[0]
        metrics = {key: float(row[key]) for key in (
            "cpu_mean_ms", "cpu_p95_ms", "gpu_mean_ms", "idle_ms", "release_ms",
            "module_ms", "create_ms", "first_frame_ms", "switch_total_ms")}
        if not all(math.isfinite(value) and value >= 0 for value in metrics.values()):
            raise RuntimeError("The renderer CSV contains invalid timing values")
        print(f"EXPERIMENT_RESULT: {json.dumps(metrics)}")
        return 0

    results = read_results(completed.stdout)
    if arguments.mode not in results:
        print(f"Could not find the {arguments.mode} result in program output", file=sys.stderr)
        return 1

    print(f"EXPERIMENT_RESULT: {json.dumps(results[arguments.mode])}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
