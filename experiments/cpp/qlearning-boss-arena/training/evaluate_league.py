"""Independent fixed-seed cross evaluation, including frozen learned player opponents."""
import argparse
import hashlib
import json
from pathlib import Path
import torch
from league import FrozenPolicy, evaluate_roster
from league_environment import LeagueEnvironment


def evaluate_run(run, checkpoint="best", games=20, seed=2000000):
    root = Path(run)
    if checkpoint not in ("best", "latest") or games < 1 or seed < 0:
        raise ValueError("Invalid evaluation settings")
    torch.set_num_threads(1)
    boss = FrozenPolicy(torch.load(root / (checkpoint + ".pt"), map_location="cpu", weights_only=True), "boss")
    manifest = json.loads((root / "league/manifest.json").read_text(encoding="utf-8"))
    roster = [(f"rule-player-{b}", None, b) for b in range(5)]
    for entry in manifest["entries"]:
        if entry["role"] != "player":
            continue
        path = root / "league" / entry["file"]
        if path.resolve().parent != (root / "league").resolve():
            raise ValueError("Invalid snapshot path")
        if hashlib.sha256(path.read_bytes()).hexdigest() != entry["sha256"]:
            raise ValueError("Snapshot checksum mismatch")
        policy = FrozenPolicy(torch.load(path, map_location="cpu", weights_only=True), "player")
        roster.append((entry["id"], policy, None))
    return evaluate_roster(boss, LeagueEnvironment(1), roster, games, seed)


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("run")
    parser.add_argument("--checkpoint", choices=("best", "latest"), default="best")
    parser.add_argument("--games", type=int, default=20)
    parser.add_argument("--seed", type=int, default=2000000)
    args = parser.parse_args()
    print(json.dumps(evaluate_run(args.run, args.checkpoint, args.games, args.seed), indent=2))
