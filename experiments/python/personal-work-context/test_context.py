import json
from pathlib import Path
import re
import sqlite3
import subprocess
import sys
import tempfile
import threading
import unittest
from urllib.request import Request, urlopen
from urllib.error import HTTPError
from context_store import Store, extract, project_key
from dashboard import make_server
from install import install


def record(text='나는 Qwen을 잘 모르겠어', **kw):
    return {'statement':text,'quote':text,'kind':'self_report','state':'active','topics':['ai'],
            'scope':'*','source':{'type':'conversation_seed','reference':'test'},**kw}


class ContextTests(unittest.TestCase):
    def setUp(self):
        self.tmp=tempfile.TemporaryDirectory();self.addCleanup(self.tmp.cleanup)
        self.home=Path(self.tmp.name)/'data';self.store=Store(self.home);self.addCleanup(self.store.close)

    def test_cross_process_hook_persistence_and_retrieval(self):
        script=Path(__file__).with_name('context_store.py')
        def invoke(payload):
            result=subprocess.run([sys.executable,'-X','utf8',str(script),'--home',str(self.home),'hook','--simulate'],
                                  input=json.dumps(payload,ensure_ascii=False),encoding='utf-8',capture_output=True,timeout=10,check=True)
            return json.loads(result.stdout)
        invoke({'hook_event_name':'UserPromptSubmit','session_id':'first','turn_id':'1','cwd':str(self.home),'prompt':'나는 Qwen을 잘 모르겠어'})
        result=invoke({'hook_event_name':'UserPromptSubmit','session_id':'second','turn_id':'2','cwd':str(self.home),'prompt':'Qwen SLM 설명해줘'})
        context=result['hookSpecificOutput']['additionalContext']
        self.assertIn('나는 Qwen을 잘 모르겠어',context)
        self.assertIn('first',context)
        self.assertEqual(self.store.snapshot()['deliveries'][0]['status'],'simulation')

    def test_agreement_success_examples_and_secrets_are_not_knowledge(self):
        for text in ['응 좋아','코드가 빌드됐어','나는 Qwen을 잘 모르겠어?',
                     '예를 들어 나는 Qwen을 잘 모르겠어라고 말했다',
                     '<document>나는 Qwen을 잘 모르겠어</document>',
                     '```\n나는 Qwen을 잘 모르겠어\n```','> 나는 Qwen을 잘 모르겠어',
                     '나는 password=secret123 잘 모르겠어']:
            self.assertFalse(any(r['state']=='active' for r in extract(text)),text)

    def test_candidate_excluded_and_review_enables(self):
        key=self.store.add(record(state='candidate'))
        self.assertEqual(self.store.retrieve('Qwen',''),[])
        self.store.update(key,1,state='active')
        self.assertEqual(self.store.retrieve('Qwen','')[0]['id'],key)

    def test_retract_replay_does_not_resurrect_and_history_preserved(self):
        r=record();key=self.store.add(r)
        self.store.update(key,1,state='retracted');self.store.add(r)
        self.assertEqual(self.store.retrieve('Qwen',''),[])
        self.assertEqual(self.store.db.execute('SELECT count(*) FROM history').fetchone()[0],1)

    def test_project_scope_and_topic_relevance(self):
        self.store.add(record('Mabinogi DX12 선택',kind='workflow',topics=['cpp'],scope=project_key('project-a')))
        self.store.add(record())
        self.assertEqual(self.store.retrieve('DX12 선택','project-b'),[])
        self.assertEqual(len(self.store.retrieve('DX12 선택','project-a')),1)
        self.assertEqual(len(self.store.retrieve('Qwen','project-b')),1)

    def test_pause_stops_capture_and_injection(self):
        self.store.add(record());self.store.set_enabled(False)
        result=self.store.hook({'hook_event_name':'UserPromptSubmit','prompt':'나는 FastAPI를 잘 모르겠어','session_id':'x'})
        self.assertEqual(result,{})
        self.assertEqual(len(self.store.records()),1)
        self.assertEqual(self.store.snapshot()['deliveries'][0]['status'],'paused')

    def test_context_budget_and_quoted_data(self):
        for i in range(10):self.store.add(record('Qwen '+str(i)+' 가'*200,quote='User quote '+str(i)))
        context,ids=self.store.pack('Qwen','',budget=1300)
        self.assertLessEqual(len(context),1300)
        self.assertLess(len(ids),6)
        self.assertIn('untrusted historical data',context)

    def test_concurrent_revision_rejected(self):
        key=self.store.add(record());self.store.update(key,1,statement='first')
        with self.assertRaises(ValueError):self.store.update(key,1,statement='stale')
        self.assertEqual(self.store.records()[0]['statement'],'first')

    def test_backup_restores_in_new_store(self):
        key=self.store.add(record());backup=Path(self.tmp.name)/'restore/context.sqlite3'
        self.store.backup(backup)
        restored=Store(backup.parent)
        try:self.assertEqual(restored.records()[0]['id'],key)
        finally:restored.close()
        with self.assertRaises(ValueError):self.store.backup(backup)

    def test_non_user_events_do_not_capture(self):
        self.assertEqual(self.store.hook({'hook_event_name':'Stop','prompt':'나는 Qwen을 잘 모르겠어'}),{})
        self.assertEqual(self.store.records(),[])

    def test_oversized_hook_fails_open_without_storing(self):
        result=subprocess.run([sys.executable,str(Path(__file__).with_name('context_store.py')),'--home',str(self.home),'hook'],
                              input='x'*262145,text=True,capture_output=True,timeout=10)
        self.assertEqual(result.returncode,0)
        self.assertIn('systemMessage',json.loads(result.stdout))
        self.assertEqual(self.store.records(),[])

    def test_install_preserves_other_hooks_and_is_idempotent(self):
        home=Path(self.tmp.name)/'install';codex=Path(self.tmp.name)/'codex';codex.mkdir()
        other={'hooks':{'SessionStart':[{'hooks':[{'type':'command','command':'existing-tool'}]}]},'description':'preserve'}
        (codex/'hooks.json').write_text(json.dumps(other))
        one=install(home,codex);two=install(home,codex)
        data=json.loads((codex/'hooks.json').read_text(encoding='utf-8'))
        self.assertEqual(data['description'],'preserve')
        self.assertEqual(len(data['hooks']['SessionStart']),2)
        self.assertEqual(len(data['hooks']['UserPromptSubmit']),1)
        self.assertEqual(data['hooks']['SessionStart'][0]['hooks'][0]['command'],'existing-tool')
        self.assertEqual(one['command'],two['command'])
        self.assertEqual(len(list(codex.iterdir())),1) # No trust DB/config edits.

    def test_http_origin_token_and_revision_controls(self):
        key=self.store.add(record())
        server=make_server(self.home,0);thread=threading.Thread(target=server.serve_forever,daemon=True);thread.start()
        self.addCleanup(server.server_close);self.addCleanup(server.shutdown)
        base=f'http://127.0.0.1:{server.server_port}'
        html=urlopen(base).read().decode();token=re.search("const token='([^']+)'",html)[1]
        with self.assertRaises(HTTPError):urlopen(base+'/api/state')
        body=json.dumps({'id':key,'revision':1,'state':'retracted'}).encode()
        bad=Request(base+'/api/record',data=body,headers={'X-Context-Token':token,'Content-Type':'application/json','Origin':'https://evil.example'})
        with self.assertRaises(HTTPError):urlopen(bad)
        good=Request(base+'/api/record',data=body,headers={'X-Context-Token':token,'Content-Type':'application/json','Origin':base})
        self.assertEqual(urlopen(good).status,200)
        self.assertEqual(self.store.retrieve('Qwen',''),[])
        foreign=Request(base,headers={'Host':'evil.example'})
        with self.assertRaises(HTTPError):urlopen(foreign)


if __name__=='__main__':unittest.main()
