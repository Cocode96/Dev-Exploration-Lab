import copy
import json
from pathlib import Path
import random
import subprocess
import sys
import tempfile
import unittest
import numpy as np
import torch
from algorithms import Agent
from environment import Environment
from league_environment import LeagueEnvironment, player_mask
from league import OpponentPool, FrozenPolicy, episode, evaluate_roster
from train import defaults, run, validate


class LeagueTests(unittest.TestCase):
    def setUp(self):
        torch.set_num_threads(1)
        self.c = defaults() | dict(mode="QTABLE", training="league", episodes=3,
                                  eval_every=3, eval_games=1, snapshot_every=1,
                                  rule_probability=0., pool_size=2, batch=16)

    def test_role_contract_and_legacy_checkpoint(self):
        boss = Agent(self.c)
        legacy = boss.checkpoint()
        legacy.pop("role")
        legacy.pop("contract")
        FrozenPolicy(legacy, "boss")
        boss.restore(legacy)
        player = Agent(self.c | dict(mode="DQN", role="player"))
        with self.assertRaises(ValueError):
            player.restore(legacy)
        with self.assertRaises(ValueError):
            boss.restore(player.checkpoint())
        with self.assertRaises(ValueError):
            FrozenPolicy(player.checkpoint(), "boss")
        with self.assertRaises(ValueError):
            validate(self.c | dict(rule_probability=1.))

    def test_old_rule_episode_matches_chunked_episode(self):
        old, new = Environment(0), LeagueEnvironment(1)
        for bot in range(5):
            old.set_bot(bot)
            new.set_bot(bot)
            x, mask = old.reset(123)
            total = 0.
            while True:
                x, mask, r, done, _, win, loss = old.step(old.baseline_action())
                total += r
                if done:
                    break
            reward, nw, nl = episode(new, None, None, 123)
            self.assertEqual((win, loss), (nw, nl))
            np.testing.assert_array_equal(x, new.observation()[0])
            np.testing.assert_array_equal(old.stats(), new.stats())
            self.assertAlmostEqual(total, reward, places=4)

    def test_player_inputs_and_determinism(self):
        env = LeagueEnvironment()
        def trace(action):
            env.reset(88)
            items = []
            for _ in range(20):
                result = env.advance(env.baseline_action(), action)
                items.append((result[0].tolist(), result[2].tolist(), result[3:]))
                if result[4]:
                    break
            return items
        self.assertEqual(trace(1), trace(1))
        self.assertNotEqual(trace(1), trace(5))
        env.reset(88)
        self.assertTrue(player_mask(env.player_observation()).all())
        env.advance(0, 10)
        self.assertFalse(player_mask(env.player_observation())[9:].any())
        with self.assertRaises(RuntimeError):
            env.advance(0, 18)
        with self.assertRaises(RuntimeError):
            env.advance(0, -2)

    def test_pool_sampling_snapshot_independence_and_reload(self):
        with tempfile.TemporaryDirectory() as tmp:
            boss = Agent(self.c)
            player = Agent(self.c | dict(mode="DQN", role="player"))
            pool = OpponentPool(Path(tmp) / "first", 42, 2)
            for i in range(3):
                pool.add(boss.checkpoint(), "boss", i)
                pool.add(player.checkpoint(), "player", i)
            self.assertEqual(len(pool.candidates("player")), 2)
            frozen = copy.deepcopy(pool.policies[pool.entries[-1]["id"]].policy.state_dict())
            with torch.no_grad():
                for p in player.policy.parameters():
                    p.add_(1.)
            for k, v in pool.policies[pool.entries[-1]["id"]].policy.state_dict().items():
                self.assertTrue(torch.equal(v, frozen[k]))
            other = OpponentPool(Path(tmp) / "second", 42, 2)
            other.import_manifest(pool.folder / "manifest.json")
            first = [pool.choose("boss", .5)[0] for _ in range(100)]
            second = [other.choose("boss", .5)[0] for _ in range(100)]
            self.assertEqual(first, second)
            self.assertTrue(any(n.startswith("rule-player") for n in first))
            self.assertEqual(set(n for n in first if n.startswith("player")), set(e["id"] for e in pool.candidates("player")))
            manifest = json.loads((pool.folder / "manifest.json").read_text())
            path = pool.folder / manifest["entries"][0]["file"]
            with path.open("ab") as f:
                f.write(b"tampered")
            with self.assertRaises(ValueError):
                OpponentPool(Path(tmp) / "bad", 42).import_manifest(pool.folder / "manifest.json")

    def test_evaluation_is_fixed_and_rng_frozen(self):
        boss = Agent(self.c)
        player = FrozenPolicy(Agent(self.c | dict(mode="DQN", role="player")).checkpoint(), "player")
        roster = [("rule-player-3", None, 3), ("player", player, None)]
        before, prng, trng = boss.table.copy(), random.getstate(), torch.get_rng_state().clone()
        env = LeagueEnvironment(1)
        score = evaluate_roster(boss, env, roster, 2, 2000000)
        self.assertEqual(score, evaluate_roster(boss, env, roster, 2, 2000000))
        np.testing.assert_array_equal(before, boss.table)
        self.assertEqual(prng, random.getstate())
        self.assertTrue(torch.equal(trng, torch.get_rng_state()))

    def test_real_ai_matches_updates_and_two_role_resume(self):
        with tempfile.TemporaryDirectory() as tmp:
            folder = Path(tmp) / "first"
            boss = run(self.c, folder)
            rows = [json.loads(s) for s in (folder / "matches.jsonl").read_text().splitlines()]
            self.assertEqual(len(rows), 6)
            self.assertTrue(all(r["opponent"].startswith("player-") for r in rows if r["learner"] == "boss"))
            result = json.loads((folder / "finished.json").read_text())
            self.assertGreater(result["updates"], 0)
            self.assertGreater(result["player_updates"], 0)
            manifest = json.loads((folder / "league/manifest.json").read_text())
            old_hashes = [e["sha256"] for e in manifest["entries"]]
            self.assertEqual(len(manifest["entries"]), 8)
            player = torch.load(folder / "player-latest.pt", weights_only=True)
            resumed = run(self.c | dict(episodes=1), Path(tmp) / "second", league_resume=folder)
            self.assertGreater(resumed.updates, boss.updates)
            player2 = torch.load(Path(tmp) / "second/player-latest.pt", weights_only=True)
            self.assertGreater(player2["updates"], player["updates"])
            self.assertEqual(old_hashes, [e["sha256"] for e in json.loads((folder / "league/manifest.json").read_text())["entries"]])
            with self.assertRaises(ValueError):
                run(self.c, folder)

    def test_stop_and_repeated_cli_preserve_run(self):
        with tempfile.TemporaryDirectory() as tmp:
            folder = Path(tmp) / "stopped"
            folder.mkdir()
            (folder / "STOP").touch()
            run(self.c, folder)
            result = json.loads((folder / "finished.json").read_text())
            self.assertTrue(result["stopped"])
            self.assertEqual(result["episodes"], 0)
            self.assertTrue((folder / "latest.pt").exists())
            self.assertTrue((folder / "player-latest.pt").exists())
            before = {p.relative_to(folder): p.read_bytes() for p in folder.rglob("*") if p.is_file()}
            command = [sys.executable, str(Path(__file__).with_name("train.py")),
                       "--training", "league", "--mode", "QTABLE", "--run", str(folder)]
            result = subprocess.run(command, capture_output=True)
            self.assertNotEqual(result.returncode, 0)
            after = {p.relative_to(folder): p.read_bytes() for p in folder.rglob("*") if p.is_file()}
            self.assertEqual(before, after)


if __name__ == "__main__":
    unittest.main(verbosity=2)
