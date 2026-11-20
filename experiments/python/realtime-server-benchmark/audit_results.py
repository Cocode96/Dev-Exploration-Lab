"""Check accounting against saved samples; not another performance measurement."""
import gzip
import json
import sys
import hashlib
from collections import Counter
from pathlib import Path


def audit(root):
    files = sorted(Path(root).glob("*/result.json"))
    assert files, "No measured runs"
    if Path(root).name == 'matrix':
        plan=json.loads((Path(root)/'plan.json').read_text())
        assert len(files)==len(plan)==120, 'Full planned matrix is required'
        groups=Counter()
        environment=json.loads((Path(root)/'environment.json').read_text())
        source=Path(__file__).resolve().parent
        for name in ('protocol.py','server.py','loadgen.py','runner.py','csharp/Program.cs'):
            recorded=environment['source_sha256'].get(name,environment['source_sha256'].get(str(Path(name))))
            assert hashlib.sha256((source/name).read_bytes()).hexdigest()==recorded, name
    for path in files:
        r = json.loads(path.read_text())
        if Path(root).name == 'matrix':
            groups[tuple(r[k] for k in ('variant','scenario','clients','rate','room_size'))]+=1
        with gzip.open(path.parent / "loadgen.json.samples.json.gz", "rt") as f:
            samples = json.load(f)
        assert r["sent"] + r["not_sent"] == r["target_inputs"], path
        assert r["completed"] + r["missing"] == r["sent"], path
        assert r["completed_in_window"] <= r["completed"], path
        assert sum(r["statuses"].values()) == r["completed"], path
        assert len(samples["rtt_ms"]) == r["completed"], path
        assert len(samples["schedule_lag_ms"]) == r["sent"], path
        assert r["tx_bytes"] == 128 * r["sent"], path
        assert r["timeout_count"] == r["missing"] + r["late_responses"], path
        assert r["connected"] + r["connect_errors"] == r["clients"], path
        if "snapshot_delivery_ms" in samples:
            assert len(samples["snapshot_delivery_ms"]) == r["snapshots"], path
            assert all(v >= -.001 for v in samples["snapshot_delivery_ms"]), path
        if r["scenario"] == "echo":
            assert r["snapshots"] == 0, path
        assert r["server_cpus"] == [2, 3] and r["generator_cpus"] == [4, 5, 6, 7], path
    if Path(root).name == 'matrix':
        assert len(groups)==40 and set(groups.values())=={3}, groups
    result = dict(runs_checked=len(files), accounting_passed=True, sample_lengths_passed=True)
    (Path(root) / "audit.json").write_text(json.dumps(result, indent=2))
    print(json.dumps(result))


if __name__ == "__main__":
    audit(sys.argv[1])
