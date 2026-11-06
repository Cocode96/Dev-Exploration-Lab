import json
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

from companion import capture_feedback, clarification_for, generation_result
from conversation_data import clean_message, collect
from decision_memory import recall, retract_record
from lab import validate_split


class ConversationLearningTests(unittest.TestCase):
    def test_generation_reports_length_cutoff_and_natural_eos_separately(self):
        self.assertEqual(generation_result([1, 2, 3], 99, 3)["finish_reason"], "length")
        self.assertEqual(generation_result([1, 2, 99], 99, 3)["finish_reason"], "eos")
        self.assertEqual(generation_result([1], 99, 3)["finish_reason"], "stopped")

    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.root = Path(self.temp.name)
        self.store = self.root / "memory.sqlite3"

    def test_only_user_and_final_messages_enter_collection(self):
        logs = self.root / "logs"
        logs.mkdir()
        records = [{"type": "session_meta", "payload": {"id": "test-thread", "cwd": "example"}}]
        for role, phase, text in [("developer", None, "exclude"), ("assistant", "analysis", "exclude"),
                                  ("assistant", "commentary", "exclude"), ("user", None, "원문은 바꾸지 말고 보존해줘"),
                                  ("assistant", "final_answer", "원문을 보존할게.")]:
            records.append({"type": "response_item", "payload": {"type": "message", "role": role, "phase": phase,
                            "content": [{"type": "input_text", "text": text}]}})
        records.append({"type": "response_item", "payload": {"type": "reasoning", "content": "exclude"}})
        (logs / "test.jsonl").write_text(''.join(json.dumps(r, ensure_ascii=False)+'\n' for r in records), encoding="utf-8")
        report = collect(logs, self.root / "out")
        self.assertEqual(report["user_messages"], 1)
        self.assertEqual(report["assistant_final_messages"], 1)
        row = json.loads((self.root / "out/correction-candidates.jsonl").read_text(encoding="utf-8"))
        self.assertFalse(row["accepted_by_user"])
        self.assertTrue(row["source"].endswith(":5"))
        with self.assertRaises(FileExistsError):
            collect(logs, self.root / "out")

    def test_wrappers_credentials_and_question_choices_are_not_user_quotes(self):
        self.assertEqual(clean_message('<in-app-browser-context>ambient</in-app-browser-context>\n## My request:\n짧게 설명해줘'), '짧게 설명해줘')
        self.assertIsNone(clean_message('# AGENTS.md instructions\nnot user speech'))
        self.assertIsNone(clean_message('sk-' + 'x' * 25))
        reply = '<send_user_message_question_reply>' + json.dumps([{"question": "앞으로 이렇게 할까?", "answer": "보류"}]) + '</send_user_message_question_reply>'
        self.assertEqual(clean_message(reply), '보류')

    def test_explicit_instruction_and_literal_reason_are_saved(self):
        text = '앞으로 설명은 짧게 해줘. 왜냐하면 읽을 시간이 부족하니까'
        event = capture_feedback(text, self.store, 'example', 'test:1')
        self.assertEqual(event['classification'], 'explicit_decision')
        self.assertEqual(recall(self.store, 'example')[0]['reason'], '읽을 시간이 부족하니까')
        self.assertEqual(recall(self.store, 'example')[0]['quote'], text)

    def test_questions_and_uncertain_disagreement_are_not_confirmed_preferences(self):
        for text in ('왜 이렇게 했어?', '이건 내가 아닌 것 같아', '앞으로 짧게 할까?', '원문은 왜 바꿨어?'):
            with self.subTest(text=text):
                event = capture_feedback(text, self.store, 'example', 'test:1')
                self.assertIsNone(event['memory'])
        self.assertFalse(self.store.exists())

    def test_recapture_does_not_revive_retracted_preferences(self):
        text = '앞으로 원문은 보존해줘'
        event = capture_feedback(text, self.store, 'example', 'test:1')
        retract_record(self.store, 'example', event['memory']['id'], 1, 'test withdrawal')
        self.assertIsNone(capture_feedback(text, self.store, 'example', 'test:2')['memory'])
        self.assertEqual(recall(self.store, 'example'), [])

    def test_automatic_capture_survives_a_new_process_without_remember_command(self):
        inputs = self.root / 'turns.txt'
        inputs.write_text('앞으로 답변은 짧게 해줘\n왜 이렇게 했어?\n', encoding='utf-8')
        lab = Path(__file__).with_name('lab.py')
        subprocess.run([sys.executable, '-X', 'utf8', str(lab), 'talk', '--scope', 'example', '--memory-store', str(self.store),
                        '--input-file', str(inputs), '--capture-only', '--output', str(self.root / 'session')], check=True, capture_output=True)
        result = subprocess.run([sys.executable, '-X', 'utf8', str(lab), 'recall', '--scope', 'example', '--memory-store', str(self.store)],
                                check=True, capture_output=True, text=True, encoding='utf-8')
        rows = json.loads(result.stdout)
        self.assertEqual(len(rows), 1)
        events = [json.loads(line) for line in (self.root / 'session/conversation.jsonl').read_text(encoding='utf-8').splitlines()]
        self.assertEqual(events[1]['classification'], 'candidate')

    def test_same_source_conversation_cannot_leak_into_evaluation(self):
        with self.assertRaisesRegex(ValueError, 'source conversation'):
            validate_split([{'prompt':'a','source_thread':'same'}], [{'prompt':'b','source_thread':'same'}])

    def test_explicit_length_correction_updates_memory_without_manual_save(self):
        capture_feedback('앞으로 설명은 짧게 해줘', self.store, 'example', 'test:1')
        capture_feedback('앞으로 설명은 자세히 해줘', self.store, 'example', 'test:2')
        active = recall(self.store, 'example')
        self.assertEqual(len(active), 1)
        self.assertEqual(active[0]['version'], 2)
        self.assertIn('자세히', active[0]['statement'])

    def test_native_companion_transcript_can_be_collected_again(self):
        logs = self.root / 'conversation-session'
        logs.mkdir()
        (logs / 'conversation.jsonl').write_text(json.dumps({'role':'user','text':'왜 이렇게 했어?','classification':'candidate'},ensure_ascii=False)+'\n',encoding='utf-8')
        report = collect(logs, self.root / 'collected')
        self.assertEqual(report['correction_candidates'], 1)
        with self.assertRaises(ValueError):
            collect(logs, logs / 'recursive-output')

    def test_uncertain_personal_mismatch_requests_detail_without_inventing_provenance(self):
        answer = clarification_for('이건 내가 아닌 것 같아. 왜 이렇게 했어?', 'candidate')
        self.assertIn('어떤 표현', answer)
        self.assertNotIn('제가 제안', answer)
        self.assertIsNone(clarification_for('왜 이렇게 했어?', 'candidate'))


if __name__ == '__main__':
    unittest.main()
