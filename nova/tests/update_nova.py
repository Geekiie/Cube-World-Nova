"""Run only the standalone updater in a disposable copy. Requires GitHub access.
Pass the path to a Play Nova folder containing the updater and your Alpha data1.db.
No game, server or launcher is run. No real player files are copied or modified.
"""
import sys,tempfile
from pathlib import Path
import shutil,subprocess
def put(rel,b):
 p=home/rel
 p.parent.mkdir(exist_ok=True,parents=True)
 p.write_bytes(b)
def run():
 proc=subprocess.Popen([str(home/'Update Nova.exe')],cwd=home,creationflags=subprocess.CREATE_NO_WINDOW|subprocess.BELOW_NORMAL_PRIORITY_CLASS,stdout=subprocess.PIPE,stderr=subprocess.STDOUT)
 for line in proc.stdout:
  print(line.decode('utf8','replace').rstrip())
 return proc.wait()
personal=['Save/characters.db','Save/worlds.db','Save/world_test.db','Save/map_test.db','Save/world_server_12345.db','Save/map_online_12345.db','Save/world_test.db-wal','nova/state/client/progress.json','nova/state/server/sessions.bin','nova/controls.cfg','nova/controller.cfg','options.cfg','server.cfg','nova/content/user-mod/test.lua','notes.txt']
def check():
 for rel in personal:assert (home/rel).read_bytes()==('keep '+rel).encode(),rel
 assert not (home/'nova/.update-pending').exists()
 assert not any(home.glob('.nova-install-*'))
 print('Preserved '+str(len(personal))+' personal files, no pending update.')

play=Path(sys.argv[1]).resolve()
with tempfile.TemporaryDirectory(prefix='nova-test-') as folder_name:
 home=Path(folder_name).resolve()/'Play Nova'
 home.mkdir()

 assert not (home/'Save').exists()
 shutil.copyfile(play/'data1.db',home/'data1.db')
 shutil.copyfile(play/'Update Nova.exe',home/'Update Nova.exe')
 for rel in personal:put(rel,('keep '+rel).encode())
 for rel in ('NovaCube.exe','NovaServer.exe','nova/content/lantern-vale/outgoing.lua'):put(rel,b'dummy old game file')
 put('nova/installed-files.txt',b'NovaCube.exe\nNovaServer.exe\nnova/content/lantern-vale/outgoing.lua\nSave/worlds.db\nnova/state/server/sessions.bin\noptions.cfg\nnova/controls.cfg\n..\\escaped.bin\n')
 put('NOVA-VERSION.txt',b'Cube World Nova, built 2020-01-01 00:00:00\n')
 result=run()
 check()
 assert result==0
 assert not (home/'nova/content/lantern-vale/outgoing.lua').exists()

 current=home/'NOVA-VERSION.txt'
 at=current.read_bytes()
 before=current.stat().st_mtime_ns
 assert run()==0
 assert before==current.stat().st_mtime_ns
 check()
 # Simulate termination between replacements, additions and removals in the journal.
 f1='nova/content/lantern-vale/rollback-replaced.lua'
 f2='nova/content/lantern-vale/rollback-added.lua'
 f3='nova/content/lantern-vale/rollback-retired.lua'
 f4='nova/content/lantern-vale/rollback-half.lua'
 folder='.nova-install-55ef0c6f39bd4fe1976dc3bdb4ff61d2'
 put(folder+'/old/'+f1,b'old')
 put(f1,b'new')
 put(f2,b'addition')
 put(folder+'/old/'+f3,b'retired')
 put(folder+'/old/'+f4,b'half')
 put(folder+'/new/'+f4,b'never installed')
 put(folder+'/plan.txt',('='+f1+'\n+'+f2+'\n-'+f3+'\n='+f4).encode())
 put('nova/.update-pending',folder.encode())
 put('NOVA-VERSION.txt',b'Cube World Nova dev build 2098-12-31 18:01:01\n')
 assert run()==0 and current.read_bytes().startswith(b'Cube World Nova dev build 2098')
 assert (home/f1).read_bytes()==b'old' and (home/f3).read_bytes()==b'retired' and (home/f4).read_bytes()==b'half'
 assert not (home/f2).exists()
 put('NOVA-VERSION.txt',at)
 check()
 print("Repeat, development version and interrupted installation recovered correctly.")
