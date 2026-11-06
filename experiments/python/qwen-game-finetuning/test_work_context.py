import json
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import patch
from types import SimpleNamespace
from contextlib import nullcontext, redirect_stdout
import io

from work_context import WorkContext, git_state, pack_work_context, parse_status, select_conversation_memories


class WorkContextTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.root = Path(self.temp.name)
        self.a, self.b = self.root / "alpha", self.root / "beta"
        self.a.mkdir()
        self.b.mkdir()
        self.config = self.root / "context.json"
        self.config.write_text(json.dumps({"default_project": "alpha", "projects": [
            {"id": "alpha", "root": str(self.a), "window_aliases": ["AlphaGame"], "source_dirs": ["."]},
            {"id": "beta", "root": str(self.b), "window_aliases": ["BetaGame"], "source_dirs": ["."]}]}), encoding="utf-8")
        self.clock = 1
        self.window = None
        self.context = WorkContext(self.config, lambda: self.window, lambda: self.clock)

    def git(self, *args):
        return subprocess.run(["git", "-C", str(self.a), *args], check=True, capture_output=True)

    def test_window_match_expiry_ambiguity_and_no_raw_caption(self):
        self.assertEqual(self.context.snapshot()["selection_basis"], "configured_default_not_current_activity")
        self.window = ("code.exe", "private-file - BetaGame - Visual Studio Code")
        self.context.observe()
        snap = self.context.snapshot()
        self.assertEqual(snap["project"], "beta")
        self.assertNotIn("private-file", json.dumps(snap))
        self.clock += 301
        self.assertEqual(self.context.snapshot()["project"], "alpha")
        self.context.observe()
        self.window = ("code.exe", "AlphaGame / BetaGame")
        self.context.observe()
        self.assertEqual(self.context.snapshot()["project"], "alpha")

    def test_pin_overrides_window_and_disable_stops_reading(self):
        self.window = ("code.exe", "BetaGame")
        self.context.observe()
        self.context.select("alpha")
        self.assertEqual(self.context.snapshot()["selection_basis"], "explicit_project_selection")
        self.context.set_enabled(False)
        with patch("work_context.git_state", side_effect=AssertionError("must not read")):
            self.context.probe = lambda: self.fail("must not sample")
            self.context.observe()
            self.assertEqual(self.context.snapshot("Hello"), {"enabled": False})
        self.context.set_enabled(True)
        self.context.select("auto")
        self.assertEqual(self.context.snapshot()["project"], "alpha")

    def test_invalid_id_and_outside_sources_fail_closed(self):
        with self.assertRaises(ValueError):
            self.context.select("../../outside")
        config = json.loads(self.config.read_text())
        config["projects"][0]["source_dirs"] = ["../beta"]
        self.config.write_text(json.dumps(config))
        with self.assertRaises(ValueError):
            WorkContext(self.config)

    def test_real_git_status_rename_unicode_and_nonrepo(self):
        self.git("init", "-b", "main")
        original = self.a / "한글 파일.cpp"
        original.write_text("int value = 1;\n")
        self.git("add", ".")
        self.git("-c", "user.name=Test", "-c", "user.email=test@example.invalid", "commit", "-m", "fixture")
        self.git("mv", original.name, "변경 파일.cpp")
        (self.a / ".env").write_text("SECRET=do-not-read")
        state = git_state(self.a)
        self.assertEqual(state["branch"], "main")
        self.assertEqual(state["changes"], [{"status": "R ", "path": "변경 파일.cpp", "previous_path": "한글 파일.cpp"}])
        self.assertEqual(git_state(self.b)["status"], "unavailable")
        child = self.a / "child"
        child.mkdir()
        self.assertEqual(git_state(child)["status"], "unavailable")

    def test_status_parser_handles_newlines_and_sensitive_paths(self):
        rows = parse_status(" M line\nbreak.cpp\0?? private/data.json\0?? .env\0R  new.cpp\0old.cpp\0 M last.cpp\0")
        self.assertEqual([r["path"] for r in rows], ["line\nbreak.cpp", "new.cpp", "last.cpp"])
        self.assertEqual(rows[1]["previous_path"], "old.cpp")

    def test_source_retrieval_stays_in_selected_project_and_skips_secrets(self):
        (self.a / "actor.cpp").write_text("void Update_Actor() { /* alpha */ }\n")
        (self.a / "keys.cpp").write_text('const char* api_key = "private-credential"; // Update_Actor\n')
        (self.b / "actor.cpp").write_text("void Update_Actor() { /* beta */ }\n")
        snap = self.context.snapshot("Update_Actor 설명해줘")
        self.assertEqual(len(snap["snippets"]), 1)
        self.assertIn("alpha", snap["snippets"][0]["text"])
        self.context.select("beta")
        self.assertIn("beta", self.context.snapshot("Update_Actor")["snippets"][0]["text"])

    def test_budget_excludes_large_excerpts_and_does_not_mutate_snapshot(self):
        class Tokenizer:
            def encode(self, text, **kwargs):
                return list(text)
        snapshot = {"project": "alpha", "snippets": [{"text": "x" * 900}], "git": {"changes": [{"path": "y" * 900}]}}
        text, delivered = pack_work_context(snapshot, Tokenizer(), 200)
        self.assertLessEqual(len(text), 200)
        self.assertEqual(delivered["project"], "alpha")
        self.assertEqual(len(snapshot["snippets"]), 1)
        self.assertEqual(pack_work_context(snapshot, Tokenizer(), 1)[0], "")

    def test_talk_commands_refresh_context_without_creating_memories(self):
        inputs = self.root / "inputs.txt"
        inputs.write_text("/project beta\n상태 알려줘\n/context off\n상태 알려줘\n/exit\n", encoding="utf-8")
        output, store = self.root / "run", self.root / "memory.sqlite3"
        result = subprocess.run([sys.executable, "-X", "utf8", str(Path(__file__).with_name("lab.py")), "talk", "--scope", "test",
                                 "--work-context-config", str(self.config), "--input-file", str(inputs), "--capture-only",
                                 "--output", str(output), "--memory-store", str(store)], capture_output=True, text=True, encoding="utf-8")
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertIn("프로젝트 선택: beta", result.stdout)
        self.assertEqual(json.loads((output / "context-latest.json").read_text()), {"enabled": False})
        self.assertFalse(store.exists())
        self.assertEqual(len((output / "conversation.jsonl").read_text(encoding="utf-8").splitlines()), 2)

    def test_watcher_stops_with_session(self):
        with self.context:
            self.assertTrue(self.context.thread.is_alive())
        self.assertFalse(self.context.thread.is_alive())

    def test_old_project_memory_is_only_used_when_requested(self):
        records = [{"statement": "BetaGame을 참고 대상으로 선택", "quote": "BetaGame 연결"},
                   {"statement": "설명은 짧게", "quote": "설명은 짧게 해줘"}]
        self.assertEqual(select_conversation_memories(records, "지금 작업 시작하자", {"project": "alpha"}, self.context.projects), records[1:])
        self.assertEqual(select_conversation_memories(records, "BetaGame은 왜 골랐어?", {"project": "alpha"}, self.context.projects), records)
        self.assertEqual(select_conversation_memories(records, "이전에 선택했던 프로젝트는?", {"project": "alpha"}, self.context.projects), records)

    def test_commands_ignore_case_and_unknown_commands_never_become_model_questions(self):
        inputs = self.root / "commands.txt"
        inputs.write_text("/Context\n/PROJECT\n/Project BETA\n/ConText Off\n/unknown\n/Exit\n", encoding="utf-8")
        output = self.root / "command-session"
        result = subprocess.run([sys.executable, "-X", "utf8", str(Path(__file__).with_name("lab.py")), "talk", "--scope", "test",
                                 "--work-context-config", str(self.config), "--input-file", str(inputs), "--capture-only", "--output", str(output)],
                                capture_output=True, text=True, encoding="utf-8")
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertIn("프로젝트 선택: beta", result.stdout)
        self.assertIn("알 수 없는 명령", result.stdout)
        self.assertEqual(json.loads((output / "run.json").read_text())["events"], 0)
        self.assertFalse((output / "conversation.jsonl").exists())

    def test_model_receives_current_context_and_off_clears_old_history(self):
        from companion import talk
        messages_seen = []
        class Tokenizer:
            eos_token_id = 99
            def encode(self, text, **kwargs):
                return [7] * (len(text) // 2)
            def apply_chat_template(self, messages, **kwargs):
                self.last_messages = messages
                return self.encode(json.dumps(messages, ensure_ascii=False))
            def decode(self, tokens, **kwargs):
                return "fixture answer"
        class Tokens(list):
            def __getitem__(self, key):
                return Tokens(super().__getitem__(key[1] if isinstance(key, tuple) else key))
            def tolist(self):
                return list(self)
        tokenizer = Tokenizer()
        class Model:
            device = "cpu"
            config = SimpleNamespace(use_cache=False)
            def eval(self):
                pass
            def generate(self, input_ids, **kwargs):
                messages_seen.append(tokenizer.last_messages)
                return Tokens(input_ids[0] + [1, 99])
        inputs = self.root / "gpu-free-inputs.txt"
        inputs.write_text("/project beta\n상태 알려줘\n/context off\n지금은?\n", encoding="utf-8")
        args = SimpleNamespace(output=str(self.root / "model-session"), scope="test", adapter=None,
                               work_context_config=str(self.config), memory_store=str(self.root / "memory.sqlite3"),
                               capture_only=False, input_file=str(inputs), max_new_tokens=1024, context_tokens=4096)
        fake_torch = SimpleNamespace(tensor=lambda value, **kw: value, ones_like=lambda value: value,
                                     inference_mode=nullcontext)
        with patch.dict(sys.modules, {"torch": fake_torch}), patch.object(WorkContext, "observe"), redirect_stdout(io.StringIO()):
            talk(args, {}, lambda config: (Model(), tokenizer))
        self.assertEqual(len(messages_seen), 2)
        self.assertIn('"project": "beta"', messages_seen[0][0]["content"])
        self.assertNotIn('"project": "beta"', json.dumps(messages_seen[1], ensure_ascii=False))
        self.assertEqual(len(messages_seen[1]), 2)
        rows = [json.loads(line) for line in (Path(args.output) / "conversation.jsonl").read_text(encoding="utf-8").splitlines()]
        self.assertEqual(rows[1]["work_context"]["project"], "beta")
        self.assertEqual(rows[3]["work_context"], {"enabled": False})
        self.assertEqual(rows[3]["finish_reason"], "eos")


if __name__ == "__main__":
    unittest.main()
