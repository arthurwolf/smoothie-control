import pathlib,hashlib,difflib,yaml,json
p=pathlib.Path(__file__).parent
def sha(s):return hashlib.sha256(s.encode()).hexdigest()
list0=(p/'spindles-exact.yaml').read_text(); detail0=(p/'spindle-exact.yaml').read_text()
list2=(p/'spindles-candidate.yaml').read_text();detail2=(p/'spindle-candidate.yaml').read_text()
assert sha(list2)=='676e6e8f1f82c932da76c089549dd409d9ef5d9d35abf665955e9a884d5c14f3'
assert sha(detail2)=='a187b41d5e8cfa29ff6e311e16efffa1698ea105784bb8a184e547db9bd620fc'
assert list2.count('target: "spindle.yaml"')==6
lst=list2.replace('target: "spindle.yaml"','target: "spindle-indexed.yaml"')
d=detail2.replace('id: "universal-small-spindle"','id: "universal-small-spindle-indexed"',1).replace('requires: "machine.interface_profile.spindle == true"\n','',1).replace('   - "-1"\n   - "0"','   - "0"',1).replace('  default: "-1"\n','  default: "0"\n',1)
# In indexed-only route there is no intentional default. Remove every top-level default bypass
# from the two V2 rendered visibility guards (including failure negation) and make the precision
# default navigation guard false regardless of any parameter fallback. No machine_request edit.
needle='(parameters.device ?? \\"-1\\") == \\"-1\\"'
# Match JSON-quoted source expressions; inspect actual escaped prefix. For unchanged original
# bindings this exact comparison never existed: only candidate visibility/trigger asymmetry.
n=d.count(needle); assert n>=28,n
d=d.replace(needle,'false')
a=yaml.safe_load(detail0);b=yaml.safe_load(d)
assert b['id']=='universal-small-spindle-indexed' and 'requires' not in b
assert b['parameters']['device']['default']=='0' and '-1' not in b['parameters']['device']['values']
def objs(x,kind):
 arr=[]
 def go(y):
  if isinstance(y,dict):
   if y.get('kind')==kind:arr.append(y)
   for v in y.values():go(v)
  elif isinstance(y,list):
   for q in y:go(q)
 go(x);return arr
assert objs(a,'machine_request')==objs(b,'machine_request') and objs(a,'navigate')==objs(b,'navigate')
# Original default bytes are not a candidate target. No live edits.
assert sha(detail0)=='c96d6b5509dad620513f2257748b5a8fadae881edb884cce817838d1aad5d465'
(p/'spindles-split-candidate.yaml').write_text(lst);(p/'spindle-indexed-candidate.yaml').write_text(d)
patch=''.join(difflib.unified_diff(list0.splitlines(True),lst.splitlines(True),fromfile='a/examples/interface-sets/universal-small/spindles.yaml',tofile='b/examples/interface-sets/universal-small/spindles.yaml')) + ''.join(difflib.unified_diff([],d.splitlines(True),fromfile='/dev/null',tofile='b/examples/interface-sets/universal-small/spindle-indexed.yaml'))
(p/'X446I-split-fail-closed.patch').write_text(patch)
print('list',sha(lst),'indexed',sha(d),'patch',sha(patch),'replaced default comparison',n,'unchanged machine requests',len(objs(a,'machine_request')))
