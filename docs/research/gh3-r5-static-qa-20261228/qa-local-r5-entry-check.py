"""One focused entrypoint regression: all direct paths refuse before source/runtime."""
import importlib.util,pathlib,subprocess,os,sys
root=pathlib.Path(__file__).resolve().parent
s=importlib.util.spec_from_file_location('r',root/'qa-local-runner.py');m=importlib.util.module_from_spec(s);s.loader.exec_module(m)
for f in (m.outer,m.worker,m.session):
 try:f('unapproved','unapproved')
 except ValueError as e:assert str(e).startswith('HOLD:'),str(e)
 else:raise ValueError('direct function did not refuse')
env=dict(os.environ,IRIS_GH3_LOCAL_APPROVED='1',IRIS_GH3_PRIVATE_SESSION='1')
for action in ('run','worker','session'):
 p=subprocess.run([sys.executable,'-I','-S','-B',str(root/'qa-local-runner.py'),action,'unapproved','unapproved'],env=env,text=True,capture_output=True,timeout=5)
 assert p.returncode==75 and p.stderr.startswith('HOLD:'),(action,p.returncode,p.stderr)
# Only Node executes the held JS module; it fails before the dynamic Playwright import.
node='/home/arthur/.nvm/versions/node/v22.20.0/bin/node'
p=subprocess.run([node,str(root/'qa-local-caller.mjs')],env=env,text=True,capture_output=True,timeout=5)
assert p.returncode!=0 and 'HOLD: private process network and full approved browser runtime custody absent' in p.stderr,p.stderr
assert not m.WORK.exists() and not m.CAPTURE.exists()
print('One direct-entry regression PASS: outer/worker/session functions, all three CLI routes and direct JS refuse before runtime; no paths created.')
