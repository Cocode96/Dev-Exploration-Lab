import json
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import unittest

from decision_memory import (save_record, list_records, recall, retract_record,
                             pack_memories, check_memory_citations)
from project_context import messages_for
from test_project_context import ByteTokenizer


def example(**changes):
    return {"id": "engine", "scope": "sample", "kind": "decision", "statement": "예시 엔진 사용",
            "reason": "예시 테스트를 위해", "source": "synthetic test fixture",
            "quote": "예시 테스트를 위해 예시 엔진을 쓴다", "reason_quote": "예시 테스트를 위해",
            "tags": ["엔진", "코드"], **changes}


class DecisionMemoryTests(unittest.TestCase):
    def setUp(self):
        self.temporary = tempfile.TemporaryDirectory()
        self.addCleanup(self.temporary.cleanup)
        self.folder = Path(self.temporary.name)
        self.store = self.folder / "decisions.sqlite3"

    def test_cli_save_and_recall_in_different_processes(self):
        record = self.folder / "record.json"
        record.write_text(json.dumps(example(), ensure_ascii=False), encoding="utf-8")
        script = Path(__file__).with_name("lab.py")
        common = [sys.executable, "-X", "utf8", str(script)]
        subprocess.run(common + ["remember", "--record-file", str(record), "--memory-store", str(self.store)],
                       check=True, capture_output=True)
        result = subprocess.run(common + ["recall", "--scope", "sample", "--memory-store", str(self.store)],
                                check=True, capture_output=True, text=True, encoding="utf-8")
        recovered = json.loads(result.stdout)
        self.assertEqual(recovered[0]["reason"], "예시 테스트를 위해")
        self.assertEqual(recovered[0]["version"], 1)

    def test_proposals_retractions_and_other_scopes_never_become_active_decisions(self):
        save_record(self.store, example())
        save_record(self.store, example(id="proposal", kind="proposal"))
        save_record(self.store, example(scope="another"))
        self.assertEqual([r["id"] for r in recall(self.store, "sample")], ["engine"])
        retract_record(self.store, "sample", "engine", 1, "예시 철회")
        self.assertEqual(recall(self.store, "sample"), [])
        with self.assertRaises(ValueError):
            recall(self.store, "sample", identifiers=["proposal"])
        self.assertEqual(len(recall(self.store, "another")), 1)

    def test_revisions_preserve_history_and_reject_stale_writes(self):
        save_record(self.store, example())
        save_record(self.store, example(statement="수정된 예시"), 1, "선택 변경")
        with self.assertRaisesRegex(ValueError, "Version conflict"):
            save_record(self.store, example(statement="오래된 수정"), 1, "다른 창의 수정")
        self.assertEqual([r["version"] for r in list_records(self.store, "sample", True)], [1, 2])
        self.assertEqual(recall(self.store, "sample")[0]["statement"], "수정된 예시")

    def test_unknown_reason_is_preserved_and_unquoted_reason_is_rejected(self):
        with self.assertRaisesRegex(ValueError, "supporting substring"):
            save_record(self.store, example(reason_quote="사용자가 말하지 않은 이유"))
        with self.assertRaisesRegex(ValueError, "change note"):
            save_record(self.store, example(), 1)
        save_record(self.store, example(reason=None, reason_quote=None))
        self.assertIsNone(recall(self.store, "sample")[0]["reason"])

    def test_context_budget_citations_and_project_integration(self):
        record = save_record(self.store, example())
        messages, tokens, selected = pack_memories("어떤 엔진?", [record], ByteTokenizer(), 4096, 100)
        self.assertLessEqual(len(tokens) + 100, 4096)
        self.assertIn("reason=null", messages[0]["content"])
        self.assertIn("memory:sample/engine@1", messages_for("코드?", [], selected)[1]["content"])
        self.assertTrue(check_memory_citations("예시 [memory:sample/engine@1]", selected)["references_valid"])
        self.assertFalse(check_memory_citations("예시 [memory:sample/engine@2]", selected)["references_valid"])
        with self.assertRaises(ValueError):
            pack_memories("어떤 엔진?", [record], ByteTokenizer(), 100, 100)

    def test_closed_store_can_be_backed_up_and_read_elsewhere(self):
        save_record(self.store, example())
        backup = self.folder / "backup.sqlite3"
        shutil.copy2(self.store, backup)
        self.assertEqual(list_records(self.store, "sample", True), list_records(backup, "sample", True))

    def test_reading_missing_store_does_not_silently_create_empty_memory(self):
        with self.assertRaises(FileNotFoundError):
            recall(self.store, "sample")
        self.assertFalse(self.store.exists())


if __name__ == "__main__":
    unittest.main()
