import copy
import io
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import patch
from integrations.codex.adapter import process,HOOKS
from integrations.codex.hook import run,permitted
from integrations.codex.install import configure,handlers,MARKER
from integrations.claude_code.adapter import process as claude
from integrations.setup import main as setup
from collector.protocol import Normalizer,encode


class CodexTests(unittest.TestCase):
    def test_fixture_privacy_correlation_and_no_guessed_errors(self):
        state={};events=[]
        for item in json.loads(Path('test/fixtures/codex_hooks.json').read_text()):
            dirty=dict(item,prompt='PRIVATE_CANARY',tool_input={'command':'PRIVATE_CANARY'},tool_response='PRIVATE_CANARY',last_assistant_message='PRIVATE_CANARY',transcript_path='PRIVATE_CANARY')
            events.extend(process(state,dirty))
        self.assertNotIn('PRIVATE_CANARY',json.dumps(events)+json.dumps(state))
        self.assertEqual(events[0]['event'],'session_start');self.assertEqual(events[-1]['event'],'session_complete')
        self.assertEqual({e['tool'] for e in events if 'tool' in e},{'shell','edit','other'})
        self.assertNotIn('tool_error',[e['event'] for e in events])
        self.assertEqual(sum('parent_id' in e for e in events),1)
        starts={e['tool_id']:e['agent_id'] for e in events if e['event']=='tool_start'}
        normalizer=Normalizer()
        for e in events:
            self.assertEqual(e['agent'],'codex')
            self.assertLessEqual(len(encode(normalizer.normalize(e))),385)
            if e['event']=='tool_complete':self.assertEqual(e['agent_id'],starts[e['tool_id']])

    def test_provider_isolation_missing_duplicate_interrupt(self):
        first={'session_id':'same','hook_event_name':'SessionStart'}
        a=process({},first);b=claude({},first)
        self.assertNotEqual(a[0]['session'],b[0]['session'])
        self.assertNotEqual(a[1]['agent_id'],b[1]['agent_id'])
        state={};process(state,first)
        self.assertEqual(process(state,first),[])
        result=process(state,dict(first,hook_event_name='Interrupt'))
        self.assertEqual(result[0]['event'],'agent_complete')
        for payload in ({},{'session_id':'x','hook_event_name':'PostToolUseFailure'}):
            with self.assertRaises(ValueError):process({},payload)
        self.assertEqual(process({},dict(first,hook_event_name='PostToolUse',tool_use_id='missing')),[])

    def test_store_and_unavailable_collector(self):
        with tempfile.TemporaryDirectory() as root:
            payload={'hook_event_name':'SessionStart','session_id':'private-raw-id'}
            def offline(*args,**kw):raise OSError('private')
            with self.assertRaises(OSError):run(root,payload,sender=offline)
            self.assertFalse((Path(root)/'metadata.json').exists())
            sent=[];run(root,payload,sender=lambda events,**kw:sent.extend(events))
            self.assertEqual(len(sent),2)
            self.assertNotIn('private-raw-id',(Path(root)/'metadata.json').read_text())

    def test_install_backup_scopes_selective_removal(self):
        with tempfile.TemporaryDirectory() as temporary,patch('sys.stdout',new=io.StringIO()):
            root=Path(temporary);project=root/'project';project.mkdir()
            global_file=root/'config/hooks.json';local=project/'.codex/hooks.json';state=root/'state'
            local.parent.mkdir();original={'description':'fixture','hooks':{'Stop':[{'hooks':[{'type':'command','command':'unrelated'}]}]}}
            local.write_text(json.dumps(original));raw=local.read_bytes()
            self.assertEqual(configure('install',local,state,global_file),0)
            self.assertEqual(local.read_bytes(),raw)
            self.assertEqual(configure('install',global_file,state,global_file,True),0)
            self.assertTrue(permitted(global_file,global_file,{'cwd':str(project)}))
            self.assertEqual(configure('install',local,state,global_file,True),0)
            installed=local.read_bytes()
            self.assertFalse(permitted(global_file,global_file,{'cwd':str(project)}))
            self.assertTrue(permitted(local,global_file,{'cwd':str(project)}))
            self.assertEqual(len(handlers(local)),len(HOOKS))
            self.assertEqual(configure('install',local,state,global_file,True),0)
            self.assertEqual(local.read_bytes(),installed)
            self.assertEqual(len(list(local.parent.glob('*.nc-backup-*'))),1)
            self.assertEqual(configure('remove',local,state,global_file,True),0)
            self.assertEqual(json.loads(local.read_text()),original)

    def test_provider_selection_dry_run_and_confirmation(self):
        with tempfile.TemporaryDirectory() as root,patch.dict(os.environ,{'HOME':root,'CODEX_HOME':str(Path(root)/'usercodex'),'CLAUDE_CONFIG_DIR':str(Path(root)/'userclaude')}),patch('sys.stdout',new=io.StringIO()):
            project=Path(root)/'project';project.mkdir()
            self.assertEqual(setup(['--provider','both','--project',str(project),'--dry-run']),0)
            self.assertFalse((project/'.codex').exists());self.assertFalse((project/'.claude').exists())
            with patch('builtins.input',return_value='n'):
                self.assertEqual(setup(['--provider','codex','--project',str(project)]),1)
            self.assertFalse((project/'.codex').exists())

    def test_both_install_and_codex_only_uninstall_preserves_claude(self):
        with tempfile.TemporaryDirectory() as root,patch.dict(os.environ,{'HOME':root,'CODEX_HOME':str(Path(root)/'usercodex'),'CLAUDE_CONFIG_DIR':str(Path(root)/'userclaude')}),patch('sys.stdout',new=io.StringIO()),patch('builtins.input',return_value='y'):
            project=Path(root)/'project';project.mkdir()
            self.assertEqual(setup(['--provider','both','--project',str(project)]),0)
            claude_file=project/'.claude/settings.local.json';before=claude_file.read_bytes()
            self.assertEqual(len(handlers(project/'.codex/hooks.json')),len(HOOKS))
            self.assertEqual(setup(['--provider','codex','--project',str(project),'--uninstall']),0)
            self.assertEqual(claude_file.read_bytes(),before)
            self.assertEqual(handlers(project/'.codex/hooks.json'),[])

    def test_session_end_detaches_only_sanitized_metadata(self):
        from integrations.codex.hook import main
        payload=json.dumps({'hook_event_name':'SessionEnd','session_id':'fixture','prompt':'PRIVATE_CANARY','tool_response':'PRIVATE_CANARY'}).encode()
        class Input:
            buffer=None
            def fileno(self):return 0
        incoming=Input();incoming.buffer=incoming
        with patch('sys.argv',['hook','--state-dir','/tmp/fixture-state','--settings-path','/tmp/fixture-hooks.json','--global-settings','/tmp/fixture-global.json']),patch('sys.stdin',incoming),patch('integrations.codex.hook.select.select',return_value=([incoming],[],[])),patch('integrations.codex.hook.os.read',side_effect=[payload,b'']),patch('integrations.codex.hook.permitted',return_value=True),patch('integrations.codex.hook.subprocess.Popen') as spawn,patch('integrations.codex.hook.run') as delivery:
            self.assertEqual(main(),0)
            delivery.assert_not_called()
            self.assertTrue(spawn.call_args.kwargs['start_new_session'])
            child_data=spawn.return_value.stdin.write.call_args.args[0]
            self.assertNotIn(b'PRIVATE_CANARY',child_data)
            self.assertEqual(json.loads(child_data)['hook_event_name'],'SessionEnd')
            spawn.return_value.wait.assert_not_called()

    def test_silent_real_entry_point_no_active_config(self):
        with tempfile.TemporaryDirectory() as root,patch('sys.stdout',new=io.StringIO()):
            path=Path(root)/'.codex/hooks.json';state=Path(root)/'state';global_file=Path(root)/'user/hooks.json'
            configure('install',path,state,global_file,True)
            script=Path('integrations/codex/hook.py').resolve()
            args=[sys.executable,str(script),'--state-dir',str(state),'--settings-path',str(path),'--global-settings',str(global_file),'--port','1']
            payload=json.dumps({'hook_event_name':'SessionStart','session_id':'fixture','cwd':root})
            result=subprocess.run(args,input=payload,text=True,capture_output=True,timeout=2)
            self.assertEqual((result.returncode,result.stdout,result.stderr),(0,'',''))
