import io
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import patch
from integrations.claude_code.setup import action, main, project_root, settings_paths
from integrations.claude_code.__main__ import main as configure, MARKER
from integrations.claude_code.scope import handlers, permitted

SCRIPT=Path('install-hooks.sh').resolve()


class SetupTests(unittest.TestCase):
    def setUp(self):
        self.temp=tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.home=Path(self.temp.name)/'home';self.home.mkdir()
        self.project=self.home/'project with spaces';self.project.mkdir()
        self.global_file=self.home/'.claude/settings.json'
        self.state=self.home/'state'
        self.env=patch.dict(os.environ,{'HOME':str(self.home),'CLAUDE_CONFIG_DIR':str(self.global_file.parent)})
        self.env.start();self.addCleanup(self.env.stop)

    def call(self, **kwargs):
        with patch('sys.stdout',new=io.StringIO()),patch('builtins.input',return_value='y'):
            return action(self.project,self.global_file,self.state,**kwargs)

    def test_backup_idempotence_preservation_and_removal(self):
        path=self.project/'.claude/settings.local.json';path.parent.mkdir()
        original={'permissions':{'allow':['Read']},'hooks':{'Stop':[{'hooks':[{'type':'command','command':'other-hook'}]}]}}
        raw=json.dumps(original,indent=3).encode();path.write_bytes(raw)
        self.assertEqual(self.call(dry_run=True),0)
        self.assertEqual(path.read_bytes(),raw)
        self.assertFalse(list(path.parent.glob('*.nc-backup-*')))
        self.assertEqual(self.call(),0)
        backup=list(path.parent.glob('*.nc-backup-*'))
        self.assertEqual(len(backup),1)
        self.assertEqual(backup[0].read_bytes(),raw)
        self.assertEqual(backup[0].stat().st_mode & 0o777,0o600)
        installed=path.read_bytes()
        self.assertEqual(self.call(),0)
        self.assertEqual(path.read_bytes(),installed)
        self.assertEqual(len(list(path.parent.glob('*.nc-backup-*'))),1)
        self.assertEqual(self.call(uninstall=True),0)
        self.assertEqual(json.loads(path.read_text()),original)
        self.assertEqual(len(list(path.parent.glob('*.nc-backup-*'))),2)

    def test_backup_failure_preserves_settings_and_cleans_temporary(self):
        path=self.project/'.claude/settings.local.json';path.parent.mkdir()
        original=b'{"permissions":{"allow":["Read"]}}';path.write_bytes(original)
        real_open=os.open
        def fail_backup(path,*args,**kwargs):
            if '.nc-backup-' in str(path):raise OSError('fixture backup failure')
            return real_open(path,*args,**kwargs)
        with patch('integrations.claude_code.__main__.os.open',side_effect=fail_backup),patch('sys.stderr',new=io.StringIO()):
            self.assertEqual(self.call(),1)
        self.assertEqual(path.read_bytes(),original)
        self.assertEqual(list(path.parent.iterdir()),[path])

    def test_confirmation_and_status_do_not_write(self):
        with patch('sys.stdout',new=io.StringIO()),patch('builtins.input',return_value='n'):
            self.assertEqual(action(self.project,self.global_file,self.state),1)
        self.assertFalse((self.project/'.claude').exists())
        with patch('sys.stdout',new=io.StringIO()) as output:
            self.assertEqual(main(['--project',str(self.project),'--status']),0)
        self.assertIn('assente',output.getvalue())
        self.assertFalse(self.global_file.exists())

    def test_scopes_global_only_project_override_and_removal(self):
        self.assertEqual(self.call(global_scope=True),0)
        payload={'cwd':str(self.project)}
        self.assertTrue(permitted('global',self.global_file,self.global_file,payload))
        self.assertEqual(self.call(),0)
        local=self.project/'.claude/settings.local.json'
        self.assertFalse(permitted('global',self.global_file,self.global_file,payload))
        self.assertTrue(permitted('project',local,self.global_file,payload))
        self.assertEqual(self.call(uninstall=True),0)
        self.assertFalse(permitted('project',local,self.global_file,payload))
        self.assertTrue(permitted('global',self.global_file,self.global_file,payload))
        self.assertEqual(self.call(global_scope=True,uninstall=True),0)
        self.assertEqual(handlers(self.global_file),[])

    def test_legacy_policy_and_shared_conflict(self):
        self.global_file.parent.mkdir()
        legacy={'hooks':{'Stop':[{'hooks':[{'type':'command','command':'legacy '+MARKER}]}]}}
        self.global_file.write_text(json.dumps(legacy))
        self.assertEqual(self.call(),0)
        local=self.project/'.claude/settings.local.json'
        self.assertFalse(permitted('project',local,self.global_file,{'cwd':str(self.project)}))
        self.assertEqual(self.call(global_scope=True),0)
        self.assertTrue(permitted('project',local,self.global_file,{'cwd':str(self.project)}))
        shared=local.with_name('settings.json');shared.write_text(json.dumps(legacy))
        with self.assertRaises(ValueError):self.call()
        self.assertEqual(self.call(uninstall=True),0)
        self.assertFalse(handlers(local));self.assertFalse(handlers(shared))

    def test_script_arbitrary_cwd_relative_paths_spaces_and_symlink(self):
        link=self.home/'installer-link';link.symlink_to(SCRIPT)
        env=dict(os.environ,NC_PYTHON=sys.executable)
        result=subprocess.run([str(link),'--project','project with spaces','--dry-run'],cwd=self.home,env=env,capture_output=True,text=True,timeout=5)
        self.assertEqual(result.returncode,0,result.stderr)
        self.assertIn(str(self.project/'.claude/settings.local.json'),result.stdout)
        self.assertFalse((self.project/'.claude').exists())
        bindir=self.home/'python bin';bindir.mkdir();(bindir/'python-link').symlink_to(sys.executable)
        env['NC_PYTHON']='./python bin/python-link'
        relative_python=subprocess.run([str(SCRIPT),'--project','project with spaces','--dry-run'],cwd=self.home,env=env,capture_output=True,text=True,timeout=5)
        self.assertEqual(relative_python.returncode,0,relative_python.stderr)
        env['NC_PYTHON']=sys.executable
        menu=subprocess.run([str(SCRIPT)],input='1\n7\n',cwd=self.project,env=env,capture_output=True,text=True,timeout=5)
        self.assertEqual(menu.returncode,0)
        self.assertIn('Select providers',menu.stdout)
        self.assertIn('Select scope or action',menu.stdout)

    def test_new_hook_execution_is_cwd_independent_and_guarded(self):
        self.call(global_scope=True);self.call()
        command=handlers(self.global_file)[0]['command']
        hook_script=SCRIPT.parent/'integrations/claude_code/hook.py'
        state=self.home/'unused-global-state'
        payload=json.dumps({'hook_event_name':'SessionStart','session_id':'fixture','cwd':str(self.project)})
        result=subprocess.run([sys.executable,str(hook_script),'--state-dir',str(state),'--scope','global','--settings-path',str(self.global_file),'--global-settings',str(self.global_file)],input=payload,cwd=self.home,capture_output=True,text=True,timeout=2)
        self.assertEqual((result.returncode,result.stdout,result.stderr),(0,'',''))
        self.assertFalse((state/'metadata.json').exists())
        self.assertEqual(json.loads((state/'diagnostics.json').read_text())['scope_skipped'],1)
        self.assertIn('--scope global',command)

    def test_worktree_local_and_shared_locations(self):
        base=self.home/'git-main';base.mkdir()
        subprocess.run(['git','init','-q',str(base)],check=True,capture_output=True)
        subprocess.run(['git','-C',str(base),'-c','user.name=Fixture','-c','user.email=fixture@example.invalid','commit','-q','--allow-empty','-m','fixture'],check=True,capture_output=True)
        worktree=self.home/'worktree'
        subprocess.run(['git','-C',str(base),'worktree','add','-q','-b','fixture-branch',str(worktree)],check=True,capture_output=True)
        root=project_root(worktree)
        local,shared=settings_paths(root)
        self.assertEqual(root.resolve(),worktree.resolve())
        self.assertEqual(local.resolve(),(base/'.claude/settings.local.json').resolve())
        self.assertEqual(shared.resolve(),(worktree/'.claude/settings.json').resolve())

    def test_custom_global_ignores_old_default_global_file(self):
        self.call(global_scope=True)
        custom=self.home/'custom-config'/'settings.json';custom.parent.mkdir()
        custom.write_bytes(self.global_file.read_bytes())
        self.assertTrue(permitted('global',custom,custom,{'cwd':str(self.project)}))

    def test_custom_config_directory_and_malformed_settings(self):
        self.global_file.parent.mkdir();self.global_file.write_text('{bad json')
        with patch('sys.stderr',new=io.StringIO()) as errors:
            self.assertEqual(main(['--global','--status','--invocation-cwd',str(self.project)]),1)
        self.assertIn('JSON non valida',errors.getvalue())
        self.assertEqual(self.global_file.read_text(),'{bad json')
        self.assertFalse(list(self.global_file.parent.glob('*.nc-backup-*')))
