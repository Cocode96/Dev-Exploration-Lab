"""Asymmetric alternating league: frozen historical opponents, never shared live weights."""
from copy import deepcopy
import hashlib
import json
from pathlib import Path
import random
import numpy as np
import torch
from algorithms import Agent, network, tensor
from environment import table_state
from league_environment import LeagueEnvironment, player_mask


class FrozenPolicy:
    def __init__(self, data, role):
        contract = "player-v1-32x18" if role == "player" else "boss-v1-24x6"
        if (data.get("version") != 1 or data.get("role", "boss") != role
                or data.get("contract", "boss-v1-24x6") != contract):
            raise ValueError("Snapshot role/contract mismatch")
        self.role, self.mode = role, data["config"]["mode"]
        if self.mode not in ("QTABLE", "DQN", "PPO", "SAC") or (role == "player" and self.mode != "DQN"):
            raise ValueError("Unsupported snapshot algorithm")
        self.table = data["table"].numpy().copy()
        if self.table.shape != (96, 6):
            raise ValueError("Snapshot table shape mismatch")
        # Initializing a frozen opponent must not consume training RNG.
        with torch.random.fork_rng():
            self.policy = network(18, 32) if role == "player" else network()
        self.policy.load_state_dict(data["policy"])
        if not all(torch.isfinite(p).all() for p in self.policy.parameters()) or not np.isfinite(self.table).all():
            raise ValueError("Non-finite snapshot")
        self.policy.eval().requires_grad_(False)

    @torch.no_grad()
    def act(self, x, mask, training=False):
        values = self.table[table_state(x)] if self.mode == "QTABLE" else self.policy(tensor(x)).numpy()
        return int(np.argmax(np.where(mask, values, -np.inf)))


class OpponentPool:
    def __init__(self, folder, seed, limit=8):
        self.folder = Path(folder)
        self.folder.mkdir(parents=True, exist_ok=True)
        self.rng, self.limit = random.Random(seed), limit
        self.entries, self.policies = [], {}

    def persist(self):
        path = self.folder / "manifest.json"
        tmp = path.with_suffix(".json.tmp")
        tmp.write_text(json.dumps(dict(version=1, entries=self.entries), indent=2), encoding="utf-8")
        tmp.replace(path)

    def add(self, data, role, episode, source="training"):
        policy = FrozenPolicy(data, role)  # validate before modifying the pool
        name = f"{role}-{len(self.entries):06d}"
        path = self.folder / (name + ".pt")
        if path.exists():
            raise ValueError("Refusing to overwrite a snapshot")
        with path.open("xb") as f:
            torch.save(deepcopy(data), f)
        entry = dict(id=name, role=role, file=path.name, episode=episode, source=source,
                     updates=data["updates"], sha256=hashlib.sha256(path.read_bytes()).hexdigest())
        self.entries.append(entry)
        self.policies[name] = policy
        active = {e["id"] for r in ("boss", "player") for e in self.candidates(r)}
        self.policies = {key: value for key, value in self.policies.items() if key in active}
        self.persist()
        return name

    def import_manifest(self, manifest):
        manifest = Path(manifest)
        data = json.loads(manifest.read_text(encoding="utf-8"))
        if data["version"] != 1:
            raise ValueError("Unsupported league manifest")
        for entry in data["entries"]:
            path = manifest.parent / entry["file"]
            if path.resolve().parent != manifest.parent.resolve():
                raise ValueError("Snapshot must be beside its manifest")
            if hashlib.sha256(path.read_bytes()).hexdigest() != entry["sha256"]:
                raise ValueError("Snapshot checksum mismatch")
            self.add(torch.load(path, map_location="cpu", weights_only=True), entry["role"],
                     entry["episode"], "resume:" + entry["id"])

    def candidates(self, role):
        return [e for e in self.entries if e["role"] == role][-self.limit:]

    def choose(self, learner_role, rule_probability):
        # Role-specific baseline mass, then 50% latest / 50% uniform recent history.
        if self.rng.random() < rule_probability:
            if learner_role == "boss":
                bot = self.rng.choice([1, 2, 3, 4])
                return f"rule-player-{bot}", None, bot
            return "rule-boss", None, None
        role = "player" if learner_role == "boss" else "boss"
        entries = self.candidates(role)
        if not entries:
            raise ValueError("Learned opponent pool is empty")
        entry = entries[-1] if self.rng.random() < .5 else self.rng.choice(entries)
        return entry["id"], self.policies[entry["id"]], None


def episode(env, boss, player, seed, train_role=None):
    bx, bm = env.reset(seed)
    px = env.player_observation()
    total, pending_reward, pending_seconds = 0., 0., 0.
    decision = True
    while True:
        if decision:
            sx, sm = bx, bm
            ba = env.baseline_action() if boss is None else boss.act(bx, bm, train_role == "boss")
        pm = player_mask(px)
        pa = -1 if player is None else player.act(px, pm, train_role == "player")
        nx, nm, npx, r, done, seconds, win, loss, decision = env.advance(ba, pa)
        total += r
        pending_reward += r
        pending_seconds += seconds
        if train_role == "player":
            player.observe(px, pm, pa, -r, npx, player_mask(npx), done, seconds)
        if done or decision:
            if train_role == "boss":
                boss.observe(sx, sm, ba, pending_reward, nx, nm, done, pending_seconds)
            pending_reward, pending_seconds = 0., 0.
        bx, bm, px = nx, nm, npx
        if done:
            return total, win, loss


def evaluate_roster(boss, env, roster, games, seed=1000000):
    rng, nrng, trng = random.getstate(), np.random.get_state(), torch.get_rng_state()
    rows = []
    try:
        for name, player, bot in roster:
            if bot is not None:
                env.set_bot(bot)
            scores = [episode(env, boss, player, seed + i) for i in range(games)]
            rows.append(dict(opponent=name, reward=float(np.mean([s[0] for s in scores])),
                             win_rate=float(np.mean([s[1] for s in scores])),
                             loss_rate=float(np.mean([s[2] for s in scores])), games=games, seed=seed))
        return rows
    finally:
        random.setstate(rng)
        np.random.set_state(nrng)
        torch.set_rng_state(trng)


def run_league(config, folder, resume=None, league_resume=None, boss_snapshots=None):
    from train import validate, save
    validate(config)
    folder = Path(folder)
    if (folder / "metrics.tsv").exists() or (folder / "league").exists():
        raise ValueError("Run already exists; use a new run folder")
    folder.mkdir(parents=True, exist_ok=True)
    random.seed(config["seed"])
    np.random.seed(config["seed"])
    torch.manual_seed(config["seed"])
    torch.set_num_threads(1)
    boss = Agent(config)
    player_config = config | dict(mode="DQN", role="player")
    player = Agent(player_config)
    pool = OpponentPool(folder / "league", config["seed"] ^ 0x51EA, config["pool_size"])
    if league_resume:
        old = Path(league_resume)
        pool.import_manifest(old / "league/manifest.json")
        boss.restore(torch.load(old / "latest.pt", map_location="cpu", weights_only=True))
        player.restore(torch.load(old / "player-latest.pt", map_location="cpu", weights_only=True))
    elif resume:
        boss.restore(torch.load(resume, map_location="cpu", weights_only=True))
    for path in boss_snapshots or []:
        pool.add(torch.load(path, map_location="cpu", weights_only=True), "boss", 0, "import:" + str(path))
    pool.add(boss.checkpoint(), "boss", 0, "initial")
    anchor = pool.add(player.checkpoint(), "player", 0, "initial")
    # Validation membership stays fixed throughout this run; growing pool checks are separate.
    roster = [(f"rule-player-{b}", None, b) for b in (1, 2, 3, 4)]
    roster.append((anchor, pool.policies[anchor], None))
    (folder / "config.json").write_text(json.dumps(config, indent=2), encoding="utf-8")
    root = Path(__file__).resolve().parents[1]
    sources = list((root / "training").glob("*.py")) + list((root / "Private").glob("*.cpp")) + list((root / "Public").glob("*.h")) + [root / "build/Release/ArenaTraining.dll"]
    provenance = dict(torch=torch.__version__, numpy=np.__version__,
                      source_sha256={str(p.relative_to(root)): hashlib.sha256(p.read_bytes()).hexdigest() for p in sources})
    (folder / "provenance.json").write_text(json.dumps(provenance, indent=2), encoding="utf-8")
    (folder / "validation-roster.json").write_text(json.dumps([r[0] for r in roster]), encoding="utf-8")
    if league_resume:
        (folder / "resume.json").write_text(json.dumps(dict(source=str(league_resume))), encoding="utf-8")
    env, validation = LeagueEnvironment(0), LeagueEnvironment(1)
    history, best_score, stale, completed, stopped = [], None, 0, 0, False
    with (folder / "metrics.tsv").open("w", buffering=1, encoding="ascii") as metrics, (folder / "matches.jsonl").open("w", buffering=1, encoding="utf-8") as matches, (folder / "league-evaluation.jsonl").open("w", buffering=1, encoding="utf-8") as evaluation:
        metrics.write("episode\treward\tmean20\teval_reward\twin_rate\tloss_rate\tloss\tactor_loss\tentropy\tkl\tepsilon\tupdates\tdealt\ttaken\tattempts\thits\tapproach\torbit\tslash\tcharge\tpulse\tfan\n")

        def record(number, reward, check, boss_stats=None):
            nonlocal best_score, stale
            er = wr = lr = float("nan")
            if check:
                rows = evaluate_roster(boss, validation, roster, config["eval_games"])
                er, wr, lr = [float(np.mean([r[k] for r in rows])) for k in ("reward", "win_rate", "loss_rate")]
                evaluation.write(json.dumps(dict(episode=number, kind="fixed-validation", results=rows)) + "\n")
                historical = [(e["id"], pool.policies[e["id"]], None) for e in pool.candidates("player")]
                evaluation.write(json.dumps(dict(episode=number, kind="current-player-pool", results=evaluate_roster(boss, validation, historical, config["eval_games"]))) + "\n")
                score = (wr, er)
                if best_score is None or score > best_score:
                    best_score, stale = score, 0
                    save(boss, folder, "best")
                    (folder / "best.json").write_text(json.dumps(dict(episode=number, win_rate=wr, reward=er)), encoding="utf-8")
                else:
                    stale += 1
                save(boss, folder, "latest")
                tmp = folder / "player-latest.pt.tmp"
                torch.save(player.checkpoint(), tmp)
                tmp.replace(folder / "player-latest.pt")
            stats = tuple(boss_stats) if boss_stats is not None else (0,) * 10
            row = (number, reward, float(np.mean(history[-20:])) if history else 0., er, wr, lr,
                   boss.loss, boss.actor_loss, boss.entropy, boss.kl,
                   boss.epsilon if boss.mode in ("QTABLE", "DQN") else float("nan"), boss.updates)
            metrics.write("\t".join(map(str, row + stats)) + "\n")

        record(0, 0., True)
        for number in range(1, config["episodes"] + 1):
            if (folder / "STOP").exists():
                stopped = True
                break
            name, opponent, bot = pool.choose("boss", config["rule_probability"])
            if bot is not None:
                env.set_bot(bot)
            reward, win, loss = episode(env, boss, opponent, config["seed"] + number * 2, "boss")
            boss_stats = env.stats().copy()
            matches.write(json.dumps(dict(episode=number, learner="boss", opponent=name,
                                         seed=config["seed"] + number * 2, reward=reward, win=win, loss=loss)) + "\n")
            name, opponent, _ = pool.choose("player", .25)
            pr, pw, pl = episode(env, opponent, player, config["seed"] + number * 2 + 1, "player")
            matches.write(json.dumps(dict(episode=number, learner="player", opponent=name,
                                         seed=config["seed"] + number * 2 + 1, reward=-pr, win=pl, loss=pw,
                                         updates=player.updates, loss_value=player.loss)) + "\n")
            history.append(reward)
            completed = number
            for learner in (boss, player):
                if learner.mode in ("QTABLE", "DQN"):
                    learner.epsilon = max(config["epsilon_min"], learner.epsilon * config["epsilon_decay"])
            check = number % config["eval_every"] == 0 or number == config["episodes"]
            snapshot = number % config["snapshot_every"] == 0 or number == config["episodes"]
            if boss.mode == "PPO" and (check or snapshot):
                boss.update_ppo()
            if snapshot:
                pool.add(boss.checkpoint(), "boss", number)
                pool.add(player.checkpoint(), "player", number)
            record(number, reward, check, boss_stats)
            if config["patience"] and stale >= config["patience"]:
                stopped = True
                break
        if boss.mode == "PPO":
            boss.update_ppo()
        if completed and pool.entries[-1]["episode"] != completed:
            pool.add(boss.checkpoint(), "boss", completed, "stop")
            pool.add(player.checkpoint(), "player", completed, "stop")
        save(boss, folder, "latest")
        tmp = folder / "player-latest.pt.tmp"
        torch.save(player.checkpoint(), tmp)
        tmp.replace(folder / "player-latest.pt")
    result = dict(episodes=completed, player_episodes=completed, stopped=stopped,
                  updates=boss.updates, player_updates=player.updates, snapshots=len(pool.entries),
                  best_validation_win_rate=best_score[0], best_validation_reward=best_score[1])
    (folder / "finished.json").write_text(json.dumps(result, indent=2), encoding="utf-8")
    print(json.dumps(result), flush=True)
    return boss
