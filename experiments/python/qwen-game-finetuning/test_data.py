import json
import tempfile
import unittest
from pathlib import Path
from types import SimpleNamespace

from lab import ROOT, read_data, train, validate_split


class DataValidationTests(unittest.TestCase):
    def test_invalid_row_reports_the_dataset_line(self):
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / "data.jsonl"
            for invalid in ("not JSON", "[]"):
                with self.subTest(invalid=invalid):
                    path.write_text('\n' + invalid, encoding="utf-8")
                    with self.assertRaisesRegex(ValueError, r"data.jsonl:2:"):
                        read_data(path)

    def test_empty_completion_and_duplicate_prompt_are_rejected(self):
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / "data.jsonl"
            path.write_text(json.dumps({"prompt": "request", "completion": " "}), encoding="utf-8")
            with self.assertRaisesRegex(ValueError, "completion"):
                read_data(path)
            row = json.dumps({"prompt": "request", "completion": "answer"})
            path.write_text(row + "\n" + row, encoding="utf-8")
            with self.assertRaisesRegex(ValueError, "duplicate"):
                read_data(path)

    def test_train_eval_leakage_is_rejected(self):
        with self.assertRaisesRegex(ValueError, "same prompt"):
            validate_split([{"prompt": "request"}], [{"prompt": " request "}])

    def test_bom_and_korean_text_are_preserved(self):
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / "data.jsonl"
            row = {"prompt": "요청", "completion": "정답"}
            path.write_text(json.dumps(row, ensure_ascii=False), encoding="utf-8-sig")
            self.assertEqual(read_data(path), [row])

    def test_training_rejects_smoke_examples_before_loading_model(self):
        args = SimpleNamespace(command="train", data=ROOT / "data/smoke.jsonl", eval_data=None)
        with self.assertRaisesRegex(ValueError, "smoke command only"):
            train(args, {})

    def test_existing_run_is_preserved_before_loading_model(self):
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / "train.jsonl"
            path.write_text(json.dumps({"prompt": "request", "completion": "answer"}), encoding="utf-8")
            args = SimpleNamespace(command="train", data=path, eval_data=None, output=folder)
            with self.assertRaises(FileExistsError):
                train(args, {})
            self.assertTrue(path.exists())


if __name__ == "__main__":
    unittest.main()
