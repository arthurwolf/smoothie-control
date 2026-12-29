"""Actual host and absent-approval refusal checks; never launches a browser."""
import pathlib,ast,importlib.util,os
P=pathlib.Path;root=P(__file__).resolve().parent
s=importlib.util.spec_from_file_location('r',root/'qa-local-runner.py');m=importlib.util.module_from_spec(s);s.loader.exec_module(m)
for p in root.glob('qa-local-*.py'):ast.parse(p.read_text())
for fn,args,need in [(m.outer,('',''),'HOLD'),(m.loopback_boundary,(os.readlink('/proc/self/ns/net'),),'host network namespace'),(m.approved_runtime_body,(),'HOLD')]:
 try:fn(*args)
 except ValueError as e:assert need in str(e),str(e)
 else:raise ValueError('expected fail-closed gate')
assert not m.WORK.exists() and not m.CAPTURE.exists()
print('Three actual host/absent approval prelaunch refusal checks: PASS; paths absent.')
