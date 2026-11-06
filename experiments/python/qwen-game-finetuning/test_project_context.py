import tempfile
import unittest
from pathlib import Path
from types import SimpleNamespace

from lab import project_command
from project_context import scan_project, retrieve, pack_context, check_citations


class ByteTokenizer:
    def apply_chat_template(self, messages, **kwargs):
        return list((str(messages)).encode("utf-8"))


class ProjectContextTests(unittest.TestCase):
    def test_scan_excludes_artifacts_and_keeps_korean_and_line_numbers(self):
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder)
            (root / "Engine").mkdir()
            (root / "Engine/main.cpp").write_bytes("// 한글\nvoid CGame::Update() {}\n".encode("cp949"))
            for directory in ("x64", ".git", "EngineSDK", "ThirdPartyLib"):
                (root / directory).mkdir()
                (root / directory / "copy.cpp").write_text("void CGame::Update() {}")
            (root / "secret.env").write_text("SECRET=ignored")
            documents, skipped = scan_project(root)
            self.assertEqual([d["path"] for d in documents], ["Engine/main.cpp"])
            self.assertEqual(documents[0]["lines"][0], "// 한글")
            self.assertFalse(skipped)
            hit = retrieve(documents, "갱신 설명", ["Update"])[0]
            self.assertIn("2: void CGame::Update() {}", hit["text"])

    def test_missing_outside_and_excluded_source_roots_are_rejected(self):
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder)
            (root / "build").mkdir()
            for selection in ("..", "missing", "build"):
                with self.subTest(selection=selection), self.assertRaises(ValueError):
                    scan_project(root, [selection])

    def test_inventory_refreshes_after_source_changes_and_deduplicates(self):
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / "a.cpp"
            path.write_text("old")
            first, _ = scan_project(folder, [".", "."])
            path.write_text("new")
            second, _ = scan_project(folder)
            self.assertEqual(len(first), 1)
            self.assertNotEqual(first[0]["sha256"], second[0]["sha256"])

    def test_binary_and_oversized_sources_are_reported(self):
        with tempfile.TemporaryDirectory() as folder:
            (Path(folder) / "binary.cpp").write_bytes(b"a\0b")
            (Path(folder) / "large.h").write_bytes(b"x" * (1024 * 1024 + 1))
            documents, skipped = scan_project(folder)
            self.assertEqual(documents, [])
            self.assertEqual(len(skipped), 2)

    def test_retrieval_does_not_fabricate_matches_and_respects_file_filter(self):
        docs = [{"path": "a.cpp", "lines": ["void CGame::Update() {}"], "sha256": "a"},
                {"path": "b.cpp", "lines": ["void CGame::UpdateEverything() {}"], "sha256": "b"}]
        self.assertEqual([c["path"] for c in retrieve(docs, "Update")], ["a.cpp"])
        self.assertEqual(retrieve(docs, "UnknownSymbol"), [])
        self.assertEqual(retrieve(docs, "Update", files=["b.cpp"]), [])
        with self.assertRaises(ValueError):
            retrieve(docs, "갱신 설명")
        with self.assertRaises(ValueError):
            retrieve(docs, "Update", files=["missing.cpp"])

    def test_context_budget_and_citation_ranges(self):
        candidates = [{"path": "a.cpp", "start": 1, "end": 3, "text": "1: void Update() {}"}]
        messages, tokens, selected = pack_context("Update", candidates, ByteTokenizer(), 2000, 100)
        self.assertLessEqual(len(tokens) + 100, 2000)
        self.assertEqual(messages[0]["role"], "system")
        with self.assertRaises(ValueError):
            pack_context("Update", candidates, ByteTokenizer(), 100, 100)
        self.assertTrue(check_citations("설명 [a.cpp:1-3]", selected)["ranges_valid"])
        for bad in ("no citation", "[a.cpp:3-5]", "[invented.cpp:1]", "[a.cpp:3-1]"):
            self.assertFalse(check_citations(bad, selected)["ranges_valid"])

    def test_output_cannot_modify_target_or_overwrite_previous_evidence(self):
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder) / "project"
            root.mkdir()
            args = SimpleNamespace(project=str(root), project_config=None, source_dir=None,
                                   exclude=[], output=str(root / "answer"))
            with self.assertRaises(ValueError):
                project_command(args, {})
            existing = Path(folder) / "previous.json"
            existing.write_text("preserve")
            args.output = str(existing)
            with self.assertRaises(FileExistsError):
                project_command(args, {})
            self.assertEqual(existing.read_text(), "preserve")


if __name__ == "__main__":
    unittest.main()
