from contextlib import redirect_stdout
import io
import json
import os
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch, Mock

from code_agent import CodeWorkspace, digest, parse_call, run_agent, init_sandbox, compact_tool_history


class CodeAgentTests(unittest.TestCase):
    def test_completed_write_history_is_compact_but_read_sources_and_events_are_preserved(self):
        code = "int health = 100;\n" * 500
        original = [{"role": "assistant", "content": json.dumps({"name": "write_file", "arguments": {"path": "src/test.h", "content": code}})},
                    {"role": "tool", "content": json.dumps({"path": "src/test.h", "status": "written", "sha256": "abc", "diff": code})},
                    {"role": "assistant", "content": json.dumps({"name": "read_file", "arguments": {"path": "src/test.h"}})},
                    {"role": "tool", "content": json.dumps({"path": "src/test.h", "content": code, "sha256": "abc"})}]
        compact = compact_tool_history(original)
        self.assertLess(len(compact[0]["content"]) + len(compact[1]["content"]), 400)
        self.assertEqual(compact[2:], original[2:])
        self.assertIn("health", original[0]["content"])
        self.assertIn("diff", original[1]["content"])

    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.base = Path(self.temp.name)
        self.root = self.base / "game"
        self.compiler = self.base / "MSBuild.exe"
        self.compiler.write_bytes(b"test placeholder, never executed")
        self.config = self.base / "agent.json"
        init_sandbox(self.root, self.config, self.compiler)
        self.workspace = CodeWorkspace(self.config, self.base / "result")

    def test_paths_cannot_escape_or_edit_configuration(self):
        for path in ("../outside.cpp", "src/../../outside.cpp", "C:/outside.cpp", "\\\\server\\file.cpp",
                     "src/../file.cpp", "src/evil.cpp:ads", "src/con.cpp", "src/test.cpp.", "src/.env", "GameSandbox.vcxproj", "src/tool.ps1"):
            with self.subTest(path=path), self.assertRaises(ValueError):
                self.workspace.write_file(path, "value")
        self.assertFalse((self.base / "outside.cpp").exists())

    def test_hardlinks_cannot_write_an_external_file(self):
        external = self.base / "external.cpp"
        external.write_text("outside")
        os.link(external, self.root / "src/link.cpp")
        with self.assertRaises(ValueError):
            self.workspace.write_file("src/link.cpp", "changed")
        self.assertEqual(external.read_text(), "outside")
        with self.assertRaises(ValueError):
            self.workspace.fingerprint()

    def test_reads_required_and_external_edits_preserved(self):
        target = self.root / "src/main.cpp"
        with self.assertRaises(ValueError):
            self.workspace.write_file("src/main.cpp", "overwrite")
        self.workspace.read_file("src/main.cpp")
        target.write_text("external editor change", encoding="utf-8")
        with self.assertRaises(ValueError):
            self.workspace.edit_file("src/main.cpp", "external", "agent")
        self.assertEqual(target.read_text(), "external editor change")

    def test_create_edit_backup_and_line_endings(self):
        path = "src/actor.h"
        self.workspace.write_file(path, "#pragma once\ninline int Health() { return 10; }\n")
        target = self.root / path
        original = b"\xef\xbb\xbf#pragma once\r\ninline int Health() { return 10; }\r\n"
        target.write_bytes(original)
        self.workspace.read_file(path)
        result = self.workspace.edit_file(path, "return 10", "return 20")
        self.assertEqual(Path(result["backup"]).read_bytes(), original)
        self.assertIn(b"\r\n", target.read_bytes())
        self.assertTrue(target.read_bytes().startswith(b"\xef\xbb\xbf"))
        self.assertIn("return 20", target.read_text(encoding="utf-8-sig"))

    def test_duplicate_fragment_and_secret_are_rejected(self):
        self.workspace.write_file("src/test.cpp", "int a = 1; int b = 1;")
        self.workspace.read_file("src/test.cpp")
        with self.assertRaises(ValueError):
            self.workspace.edit_file("src/test.cpp", "= 1", "= 2")
        with self.assertRaises(ValueError):
            self.workspace.write_file("src/keys.h", 'const char* api_key = "secret-value";')

    def test_lock_is_exclusive_and_released_on_error(self):
        with self.assertRaisesRegex(RuntimeError, "fixture"):
            with self.workspace.locked():
                with self.assertRaises(FileExistsError):
                    with self.workspace.locked():
                        pass
                raise RuntimeError("fixture")
        self.assertFalse((self.root / ".qwen-agent.lock").exists())

    def test_parser_rejects_shell_multiple_and_extra_arguments(self):
        for text in ('{"name":"shell","arguments":{}}', '{"name":"build","arguments":{"command":"whoami"}}',
                     '<tool_call>{"name":"build","arguments":{}}</tool_call>' * 2, '<tool_call>{',
                     '<tool_call>{"name":"build","arguments":{}}</tool_call><tool_call>{'):
            with self.subTest(text=text), self.assertRaises(ValueError):
                parse_call(text)
        self.assertEqual(parse_call('<tool_call>{"name":"list_files","arguments":{}}</tool_call>')["name"], "list_files")

    def test_build_profile_tampering_is_rejected_before_process_launch(self):
        (self.root / "GameSandbox.vcxproj").write_text("changed")
        with patch("code_agent.subprocess.Popen") as launch, self.assertRaises(ValueError):
            self.workspace.build()
        launch.assert_not_called()

    def test_zero_exit_without_artifact_is_not_success(self):
        process = Mock()
        process.wait.return_value = 0
        with patch("code_agent.subprocess.Popen", return_value=process):
            result = self.workspace.build()
        self.assertEqual(result["status"], "failed")
        self.assertIsNone(result["artifact"])

    def test_build_interrupt_terminates_child_before_returning(self):
        process = Mock(pid=123, returncode=-9)
        process.wait.side_effect = [KeyboardInterrupt(), -9]
        with patch("code_agent.subprocess.Popen", return_value=process), patch("code_agent.subprocess.run") as stop:
            with self.assertRaises(KeyboardInterrupt):
                self.workspace.build()
        if os.name == "nt":
            self.assertIn("/T", stop.call_args.args[0])
        else:
            process.kill.assert_called_once()

    def test_truncated_tool_call_never_writes(self):
        call = json.dumps({"name": "write_file", "arguments": {"path": "src/cut.h", "content": "#pragma once"}})
        with redirect_stdout(io.StringIO()):
            report = run_agent("fixture", self.workspace, lambda m, t: (call, False, 100), max_steps=2)
        self.assertFalse((self.root / "src/cut.h").exists())
        self.assertEqual(report["status"], "no_changes")
        self.assertTrue(report["step_limit_reached"])

    def test_real_writes_and_final_build_even_when_model_forgets_build(self):
        responses = iter([
            {"name": "list_files", "arguments": {}},
            {"name": "read_file", "arguments": {"path": "src/main.cpp"}},
            {"name": "edit_file", "arguments": {"path": "src/main.cpp", "old": "Qwen Game Sandbox", "new": "Agent Test"}},
            {"name": "write_file", "arguments": {"path": "src/health.h", "content": "#pragma once\ninline int Health() { return 100; }\n"}},
            "변경했습니다."])
        def generate(messages, tools):
            value = next(responses)
            return (json.dumps(value) if isinstance(value, dict) else value), True, 100
        def build():
            self.workspace.build_result = {"status": "passed"}
            self.workspace.build_fingerprint = self.workspace.fingerprint()
            return self.workspace.build_result
        with patch.object(self.workspace, "build", side_effect=build) as builds, redirect_stdout(io.StringIO()):
            report = run_agent("fixture", self.workspace, generate)
        self.assertEqual(report["status"], "built")
        self.assertEqual(builds.call_count, 1)
        self.assertEqual(len(report["changed_files"]), 2)
        self.assertIn("Agent Test", (self.root / "src/main.cpp").read_text())
        self.assertTrue((self.root / "src/health.h").is_file())

    def test_existing_sandbox_and_git_repository_are_preserved(self):
        with self.assertRaises(FileExistsError):
            init_sandbox(self.root, self.config, self.compiler)
        (self.root / ".git").mkdir()
        with self.assertRaises(ValueError):
            CodeWorkspace(self.config, self.base / "other-result")


if __name__ == "__main__":
    unittest.main()
