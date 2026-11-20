"""Predefined three additional pairs for the confounded N=256 game condition.
Keep them separate from the original 120 runs, including all warnings/outliers.
"""
import json
from pathlib import Path

from runner import environment, one, save_table


def main():
    out = Path("reports/reference/2026-11-20/followup-256").resolve()
    out.mkdir(exist_ok=False)
    (out / "environment.json").write_text(json.dumps(environment(), indent=2))
    plan = []
    for repeat in range(1, 4):
        for variant in (("csharp", "fastapi") if repeat % 2 else ("fastapi", "csharp")):
            plan.append(dict(variant=variant, repeat=repeat, scenario="game", clients=256,
                             rate=10, room_size=8, axis="followup"))
    (out / "plan.json").write_text(json.dumps(plan, indent=2))
    rows = []
    for i, item in enumerate(plan):
        case = {k:v for k,v in item.items() if k!="variant"}
        directory = out / f"{i:03d}_{item['variant']}_rep{item['repeat']}"
        row = one(item["variant"], case, directory, warmup=3, duration=8)
        rows.append(row)
        save_table(rows, out / "runs.csv")
        print(f"{i+1}/6 {item['variant']}: p95={row['rtt_ms_p95']:.2f}ms genlag={row['schedule_lag_ms_p95']:.2f}ms suspect={row['generator_suspect']}", flush=True)


if __name__ == "__main__":
    main()
