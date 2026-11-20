"""Rebuild tables and PNG/SVG figures from measured runs, without invented data."""
import argparse
import csv
import json
import statistics
from collections import defaultdict
from pathlib import Path

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib import font_manager
from matplotlib.ticker import FuncFormatter, NullFormatter
import numpy as np

COLORS = {"fastapi": "#cf6a27", "csharp": "#2674b8"}
LABELS = {"fastapi": "FastAPI / Uvicorn", "csharp": "ASP.NET Core (릴리스 빌드)"}
SCENARIOS = {"echo": "기본 요청/응답", "game": "이동/낚시와 방 상태 전송"}
METRICS = ["rtt_ms_p50", "rtt_ms_p95", "rtt_ms_p99", "scheduled_latency_ms_p95",
           "schedule_lag_ms_p95", "target_rate", "sent_rate", "completed_rate",
           "server_cpu_pct_one_core_mean", "server_rss_mb_max", "generator_cpu_pct_one_core_mean",
           "tick_lag_ms_p95", "tick_lag_ms_max", "snapshot_interval_ms_p95",
           "snapshot_gap_excess_ms_p95", "snapshot_delivery_ms_p95", "server_skipped_ticks", "snapshots", "rx_bytes",
           "tx_bytes", "connection_success_pct", "disconnects", "error_pct", "timeout_pct",
           "not_sent_pct", "missing", "timeout_count", "server_queue_overflow",
           "client_tx_Bps", "client_rx_Bps", "snapshot_payload_Bps"]


def configure_korean_font():
    for family in ("Malgun Gothic", "Noto Sans CJK KR", "NanumGothic", "AppleGothic"):
        try:
            font_manager.findfont(font_manager.FontProperties(family=family), fallback_to_default=False)
        except ValueError:
            continue
        plt.rcParams.update({"font.family": family, "axes.unicode_minus": False, "svg.fonttype": "path"})
        return
    raise RuntimeError("한글 글꼴이 필요합니다: 맑은 고딕 또는 Noto Sans CJK KR 등을 설치하세요.")


def group_rows(rows):
    grouped = defaultdict(list)
    for r in rows:
        key = tuple(r[k] for k in ("variant", "scenario", "clients", "rate", "room_size", "axis"))
        grouped[key].append(r)
    result = []
    for key, runs in grouped.items():
        row = dict(zip(("variant", "scenario", "clients", "rate", "room_size", "axis"), key))
        row["repeats"] = len(runs)
        row["generator_flags"] = sum(r["generator_suspect"] for r in runs)
        row["host_timing_flags"] = sum(r.get("host_timing_warning", False) for r in runs)
        row["rtt_passes_10ms"] = sum(r["rtt_p95_under_10ms"] for r in runs)
        for metric in METRICS:
            vals = [r[metric] for r in runs if r.get(metric) is not None]
            for suffix, fn in (("median", statistics.median), ("min", min), ("max", max)):
                row[f"{metric}_{suffix}"] = fn(vals) if vals else None
        result.append(row)
    return result


def series(ax, groups, xkey, metric, ylabel, threshold=None, scale=1):
    for variant in COLORS:
        rows = sorted((r for r in groups if r["variant"] == variant), key=lambda r: r[xkey])
        rows = [r for r in rows if r.get(metric + "_median") is not None]
        if not rows:
            continue
        xs = [r[xkey] for r in rows]
        ys = np.array([r[metric + "_median"] for r in rows]) * scale
        low = np.array([r[metric + "_min"] for r in rows]) * scale
        high = np.array([r[metric + "_max"] for r in rows]) * scale
        ax.errorbar(xs, ys, yerr=[np.maximum(0, ys-low), np.maximum(0, high-ys)],
                    marker="o", capsize=4, color=COLORS[variant], label=LABELS[variant])
        for x, y, r in zip(xs, ys, rows):
            if r["generator_flags"]:
                ax.scatter([x], [y], s=125, facecolors="none", edgecolors="crimson", linewidths=1.5, zorder=5)
            if r["host_timing_flags"]:
                ax.scatter([x], [y], s=155, marker="s", facecolors="none", edgecolors="#753c99", linewidths=1.5, zorder=6)
        ax.set_xticks(xs)
    if threshold is not None:
        ax.axhline(threshold, color="#555", linestyle="--", label=f"입력 응답 기준: {threshold:g}ms")
    ax.set_ylabel(ylabel)
    ax.set_xlabel({"clients": "동시 접속자 수 (명)", "rate": "사용자 한 명의 초당 입력 수 (회)",
                   "room_size": "방 안의 사용자 수 (명)"}[xkey])
    ax.grid(alpha=.22)
    ax.set_ylim(bottom=0)


def save(fig, out, name, title):
    fig.suptitle(title, fontsize=16, fontweight="bold")
    fig.text(.5, .008, "각 조건 3회 측정의 중앙값, 오차 막대: 최솟값~최댓값\n빨간 원: 부하 발생기 경고 / 보라색 사각형: 계측 시각 경고 / 로컬 환경, 서버 CPU 2개",
             ha="center", fontsize=9)
    fig.tight_layout(rect=(0, .065, 1, .92))
    fig.savefig(out / (name + ".png"), dpi=160)
    fig.savefig(out / (name + ".svg"))
    plt.close(fig)


def main():
    configure_korean_font()
    p = argparse.ArgumentParser()
    p.add_argument("input")
    a = p.parse_args()
    root = Path(a.input)
    rows = [json.loads(f.read_text()) for f in sorted(root.glob("*/result.json"))]
    if not rows:
        raise SystemExit("No measurements found")
    host_warnings = []
    for file, r in zip(sorted(root.glob("*/result.json")), rows):
        r["client_tx_Bps"] = r["tx_bytes"] / r["duration_s"]
        r["client_rx_Bps"] = r["rx_bytes"] / r["duration_s"]
        r["snapshot_payload_Bps"] = (r["snapshots"] * (128 + 64*r["room_size"]) / r["duration_s"]
                                     if r["clients"] % r["room_size"] == 0 else None)
        telemetry = json.loads((file.parent / "telemetry.json").read_text())
        start = r["config"]["start"] + r["warmup_s"]
        end = start + r["duration_s"]
        gaps = [b["at"]-a["at"] for a,b in zip(telemetry["samples"],telemetry["samples"][1:])
                if start <= b["at"] < end]
        r["monitor_gap_max_s"] = max(gaps, default=0)
        r["host_timing_warning"] = r["monitor_gap_max_s"] > .75
        if r["host_timing_warning"]:
            host_warnings.append(dict(run=file.parent.name, max_monitor_gap_s=r["monitor_gap_max_s"],
                                      input_p95_ms=r["rtt_ms_p95"], server_tick_max_ms=r["tick_lag_ms_max"]))
    (root / "host_timing_warnings.json").write_text(json.dumps(host_warnings, indent=2))
    groups = group_rows(rows)
    with (root / "summary.csv").open("w", newline="", encoding="utf-8") as f:
        w = csv.DictWriter(f, fieldnames=list(groups[0]))
        w.writeheader(); w.writerows(groups)
    out = root / "graphs"
    out.mkdir(exist_ok=True)
    plt.rcParams.update({"axes.spines.top": False, "axes.spines.right": False, "font.size": 10})
    fig, axes = plt.subplots(1, 2, figsize=(13, 4.8))
    for ax, scenario in zip(axes, ("echo", "game")):
        subset = [g for g in groups if g["scenario"] == scenario and g["axis"] == "clients"]
        series(ax, subset, "clients", "rtt_ms_p95", "입력 응답 지연 p95 (ms)", 10)
        if max((g['rtt_ms_p95_max'] or 0 for g in subset), default=0)>100:
            ax.set_yscale("log")
            ax.yaxis.set_major_formatter(FuncFormatter(lambda value, _: f"{value:g}"))
            ax.yaxis.set_minor_formatter(NullFormatter())
            ax.set_ylim(bottom=.1)
            ax.set_ylabel("입력 응답 지연 p95 (ms, 로그 축)")
        if scenario == "echo" and max(g["rtt_ms_p95_max"] for g in subset) < 10:
            # Keep every measured repeat visible, without letting the off-scale
            # 10 ms criterion compress the sub-millisecond measurements.
            upper = max(g["rtt_ms_p95_max"] for g in subset)
            ax.set_ylim(0, max(2, np.ceil(upper * 1.2 * 2) / 2))
            for line in ax.lines:
                if line.get_label() == "입력 응답 기준: 10ms":
                    line.set_label("입력 기준 10ms (표시 범위 밖)")
            ax.set_ylabel("입력 응답 지연 p95 (ms, 확대)")
        ax.set_title(f"{SCENARIOS[scenario]}\n인당 초당 10회 입력, 8인 방, 상태 전송 {'초당 10회' if scenario == 'game' else '없음'}", fontsize=11)
    axes[0].legend(fontsize=8)
    save(fig, out, "01_input_latency", "사용자 수에 따른 입력 응답 지연: 상태 전송 지연과 별도로 비교")

    fig, axes = plt.subplots(2, 1, figsize=(14, 9))
    for ax, scenario in zip(axes, ("echo", "game")):
        case_keys = sorted(set((g["clients"], g["rate"], g["room_size"]) for g in groups if g["scenario"] == scenario))
        x = np.arange(len(case_keys))
        ax.plot(x, [n*r for n,r,k in case_keys], "k--", label="목표 입력량")
        for variant in COLORS:
            lookup = {(g["clients"],g["rate"],g["room_size"]):g for g in groups if g["scenario"]==scenario and g["variant"]==variant}
            for metric, style in (("sent_rate", ":"), ("completed_rate", "-")):
                values = np.array([lookup[k][metric+"_median"] for k in case_keys])
                low = np.array([lookup[k][metric+"_min"] for k in case_keys])
                high = np.array([lookup[k][metric+"_max"] for k in case_keys])
                ax.errorbar(x, values, yerr=[values-low,high-values], linestyle=style, marker="o", capsize=3,
                            color=COLORS[variant], label=LABELS[variant]+(" 실제 전송" if metric=="sent_rate" else " 구간 내 응답 완료"))
        ax.set_xticks(x, [f"전체 {n}명\n인당 {r}회/초\n{k}인 방" for n,r,k in case_keys], fontsize=8)
        ax.set_ylabel("초당 메시지 수 (개)")
        ax.set_title(SCENARIOS[scenario])
        ax.grid(alpha=.2); ax.set_ylim(bottom=0)
    axes[0].legend(fontsize=8, ncol=2)
    save(fig, out, "02_throughput", "목표 입력량, 실제 전송량과 응답 완료량 비교 (방 상태 메시지 제외)")

    fig, axes = plt.subplots(2, 2, figsize=(13, 8))
    for col, scenario in enumerate(("echo", "game")):
        subset = [g for g in groups if g["scenario"]==scenario and g["axis"]=="clients"]
        series(axes[0,col], subset, "clients", "server_cpu_pct_one_core_mean", "서버 CPU 사용률 (배정한 CPU 2개 대비 %)", scale=.5)
        series(axes[1,col], subset, "clients", "server_rss_mb_max", "서버 최대 메모리 사용량 (RSS, MiB)")
        axes[0,col].set_title(f"{SCENARIOS[scenario]}\n인당 초당 10회 입력, 8인 방", fontsize=11)
    axes[0,0].legend(fontsize=8)
    save(fig, out, "03_resources", "입력 빈도와 방 크기를 고정했을 때 서버 CPU와 메모리 사용량")

    fig, axes = plt.subplots(2, 3, figsize=(16, 8))
    for rowindex, scenario in enumerate(("echo", "game")):
        subset = [g for g in groups if g["scenario"]==scenario]
        case_keys = sorted(set((g["clients"], g["rate"], g["room_size"]) for g in subset))
        for col, metric in enumerate(("error_pct", "timeout_pct", "not_sent_pct")):
            ax=axes[rowindex,col]
            for variant in COLORS:
                lookup={(g['clients'],g['rate'],g['room_size']):g for g in subset if g['variant']==variant}
                med=np.array([lookup[k][metric+'_median'] for k in case_keys])
                low=np.array([lookup[k][metric+'_min'] for k in case_keys])
                high=np.array([lookup[k][metric+'_max'] for k in case_keys])
                ax.errorbar(range(len(case_keys)),med,yerr=[med-low,high-med],marker='o',capsize=3,
                            color=COLORS[variant],label=LABELS[variant])
            ax.set_xticks(range(len(case_keys)),[f'{n}/{r}/{k}' for n,r,k in case_keys],rotation=60,fontsize=7)
            ax.set_xlabel('전체 인원 / 인당 초당 입력 수 / 방 인원')
            ax.set_ylabel('%'); ax.set_ylim(bottom=0); ax.grid(alpha=.2)
            ax.set_title(f"{SCENARIOS[scenario]}\n" + {"error_pct":"메시지 형식/전송 오류", "timeout_pct":"응답 누락 또는 2초 초과", "not_sent_pct":"목표 입력 중 보내지 못한 비율"}[metric], fontsize=11)
    axes[0,0].legend(fontsize=8)
    save(fig, out, "04_errors_timeouts", "통신 오류, 타임아웃과 미전송 입력을 구분한 비교")

    room = [g for g in groups if g["scenario"]=="game" and g["clients"]==128 and g["rate"]==10]
    fig, axes = plt.subplots(2, 2, figsize=(13, 8))
    series(axes[0,0], room, "room_size", "rtt_ms_p95", "입력 응답 지연 p95 (ms)", 10)
    series(axes[0,1], room, "room_size", "server_cpu_pct_one_core_mean", "CPU 사용률 (배정한 CPU 2개 대비 %)", scale=.5)
    series(axes[1,0], room, "room_size", "rx_bytes", "클라이언트 수신 데이터량 (MiB/초)", scale=1/(rows[0]["duration_s"]*2**20))
    series(axes[1,1], room, "room_size", "snapshot_gap_excess_ms_p95", "상태 수신 간격의 100ms 초과분 p95 (ms)")
    axes[0,0].legend(fontsize=8)
    save(fig, out, "05_room_size", "방 크기별 비교: 전체 128명, 인당 초당 10회 입력, 상태 전송 초당 10회\n상태 메시지 크기 = 128 + 64 × 방 인원 (바이트)")

    fig, axes = plt.subplots(3, 3, figsize=(16, 11))
    for col, (axis, key) in enumerate((("clients","clients"),("rate","rate"),("room","room_size"))):
        if axis == "clients":
            subset = [g for g in groups if g["scenario"]=="game" and g["axis"]=="clients"]
        elif axis == "rate":
            subset = [g for g in groups if g["scenario"]=="game" and g["clients"]==64 and g["room_size"]==8]
        else:
            subset = room
        series(axes[0,col], subset, key, "tick_lag_ms_p95", "예정 시각 대비 틱 시작 지연 p95 (ms)")
        series(axes[1,col], subset, key, "snapshot_gap_excess_ms_p95", "상태 수신 간격의 100ms 초과분 p95 (ms)")
        series(axes[2,col], subset, key, "snapshot_delivery_ms_p95", "틱 실행부터 상태 수신까지 p95 (ms)")
        axes[0,col].set_title({"clients": "접속자 수 변화\n인당 초당 10회 입력, 8인 방", "rate": "입력 빈도 변화\n전체 64명, 8인 방", "room": "방 크기 변화\n전체 128명, 인당 초당 10회 입력"}[axis], fontsize=11)
    axes[0,0].legend(fontsize=8)
    save(fig, out, "06_state_timing", "주기적인 방 상태 전송 지연 (초당 10회 전송)\n입력 응답의 10ms 기준과 별도로 측정")

    fig, axes = plt.subplots(1, 2, figsize=(13, 4.8))
    for ax, scenario in zip(axes, ("echo", "game")):
        subset = [g for g in groups if g["scenario"]==scenario and g["clients"]==64 and g["room_size"]==8]
        series(ax, subset, "rate", "rtt_ms_p95", "입력 응답 지연 p95 (ms)", 10)
        ax.set_yscale("log")
        ax.yaxis.set_major_formatter(FuncFormatter(lambda value, _: f"{value:g}"))
        ax.yaxis.set_minor_formatter(NullFormatter())
        ax.set_ylim(bottom=.1)
        ax.set_ylabel("입력 응답 지연 p95 (ms, 로그 축)")
        ax.set_title(f"{SCENARIOS[scenario]}\n전체 64명, 8인 방", fontsize=11)
    axes[0].legend(fontsize=8)
    save(fig, out, "07_input_rate", "접속자 수를 고정했을 때 입력 빈도에 따른 응답 지연")

    lines = ["# 반복 측정 결과", "", "각 값은 조건별 3회 실행의 중앙값이다. 대괄호는 최솟값~최댓값이며 신뢰구간이 아니다.",
             "입력 RTT는 실제 전송 시점부터 ACK 수신까지다. 상태 전송 지연은 별도 표와 그래프를 사용한다.", "",
             "| 시나리오 | 서버 | N | R/s | K | RTT p95 ms [범위] | 전송/완료/목표 msg/s | CPU 2개 대비 % | 최대 RSS MiB | 발생기 경고 회수 |", "|---|---|---:|---:|---:|---|---|---:|---:|---:|"]
    for g in sorted(groups, key=lambda r:(r["scenario"],r["clients"],r["rate"],r["room_size"],r["variant"])):
        med=lambda k:g[k+"_median"]
        lines.append(f"| {g['scenario']} | {g['variant']} | {g['clients']} | {g['rate']} | {g['room_size']} | {med('rtt_ms_p95'):.2f} [{g['rtt_ms_p95_min']:.2f}~{g['rtt_ms_p95_max']:.2f}] | {med('sent_rate'):.0f}/{med('completed_rate'):.0f}/{med('target_rate'):.0f} | {med('server_cpu_pct_one_core_mean')/2:.1f} | {med('server_rss_mb_max'):.1f} | {g['generator_flags']}/3 |")
    lines += ["", "## 상태 전송과 발생기", "", "| 서버 | N | R/s | K | 틱 지연 p95 ms [범위] | 상태 수신 간격 p95 ms | 틱 생략 중앙값 | 발생기 CPU 1코어 대비 % | 예정 전송 지연 p95 ms |", "|---|---:|---:|---:|---|---:|---:|---:|---:|"]
    for g in sorted((g for g in groups if g['scenario']=='game'), key=lambda r:(r['clients'],r['rate'],r['room_size'],r['variant'])):
        med=lambda k:g[k+"_median"]
        lines.append(f"| {g['variant']} | {g['clients']} | {g['rate']} | {g['room_size']} | {med('tick_lag_ms_p95'):.2f} [{g['tick_lag_ms_p95_min']:.2f}~{g['tick_lag_ms_p95_max']:.2f}] | {med('snapshot_interval_ms_p95'):.2f} | {med('server_skipped_ticks'):.0f} | {med('generator_cpu_pct_one_core_mean'):.1f} | {med('schedule_lag_ms_p95'):.2f} |")
    totals = {k: sum(r[k] for r in rows) for k in ('target_inputs','sent','completed','missing','timeout_count','connect_errors','disconnects','send_errors','protocol_errors')}
    lines += ["", "## 전체 실행 계수", "", "```json", json.dumps(totals, indent=2), "```", "",
              f"발생기 경고 실행: {sum(r['generator_suspect'] for r in rows)}/{len(rows)}. 경고는 미전송 >1%, 예정 전송 지연 p95 >10ms, 발생기 평균 CPU >단일 코어 85%, 연결 준비 초과 중 하나다.",
              "", "송수신량은 애플리케이션 payload 바이트다. WebSocket 프레임, TCP/IP, TLS, HTTP 연결 헤더는 포함하지 않는다.",
              "서버 카운터는 250ms 샘플링 경계의 차이며 실제 카운터 구간 길이는 각 result.json에 기록한다. 정확한 입력 코호트 처리량은 발생기 계수를 사용한다."]
    lines += ["", "## 연결과 전송량", "", "MB/s는 1,000,000 B/s이며 프레임/TCP 헤더가 제외된 payload이다. 상태량은 측정 중 실제 수신한 상태 수에 고정 상태 크기를 곱했다. 이번 조건의 모든 방은 동일 인원으로 가득 찼다.", "", "| 시나리오 | 서버 | N | R | K | 연결 성공 % | 입력 송신 MB/s | 전체 수신 MB/s | 상태 수신 MB/s | 끊김 중앙값 | 타임아웃 % |", "|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|"]
    for g in sorted(groups,key=lambda r:(r['scenario'],r['clients'],r['rate'],r['room_size'],r['variant'])):
        med=lambda k:g[k+'_median']
        lines.append(f"| {g['scenario']} | {g['variant']} | {g['clients']} | {g['rate']} | {g['room_size']} | {med('connection_success_pct'):.2f} | {med('client_tx_Bps')/1e6:.3f} | {med('client_rx_Bps')/1e6:.3f} | {med('snapshot_payload_Bps')/1e6:.3f} | {med('disconnects'):.0f} | {med('timeout_pct'):.4f} |")
    lines += ["", "## 호스트/계측 타이밍 경고", "", "측정 중 250ms 계측 간격이 750ms를 넘은 실행이다. 그래프의 보라색 사각형으로 표시하며 원본 결과에서 제외하지 않는다. 외부 간섭 가능성의 단서이지 원인 판정은 아니다.", "", "```json", json.dumps(host_warnings, indent=2), "```"]
    (root / "RESULTS.md").write_text("\n".join(lines)+"\n", encoding="utf-8")
    print(f"Wrote {len(groups)} condition summaries and 7 PNG/SVG graph pairs to {out}")


if __name__ == "__main__":
    main()
