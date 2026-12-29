import pathlib,yaml,json,copy
p=pathlib.Path('examples/interface-sets/marlin/main.yaml');s=p.read_text();lines=s.splitlines(keepends=True);tree=yaml.compose(s);x=yaml.safe_load(s)
def get(n,k):return next(v for a,v in n.value if a.value==k)
def walk(n):
 if isinstance(n,yaml.MappingNode):
  yield n
  for a,b in n.value:yield from walk(b)
 elif isinstance(n,yaml.SequenceNode):
  for b in n.value:yield from walk(b)
def find(n,i):
 if isinstance(n,dict):
  if n.get('id')==i:return n
  for v in n.values():
   if q:=find(v,i):return q
 elif isinstance(n,list):
  for v in n:
   if q:=find(v,i):return q
roots=[(get(tree,'root'),x['root'])]+[(get(v,'root'),q['root']) for v,q in zip(get(tree,'variants').value,x['variants'])]
edits=[];count=0
for n,r in roots:
 compact=any(v.get('max_width')==319 and v['root'] is r for v in x['variants'])
 if compact:
  node=next(n1 for n1 in walk(n) if any(k.value=='id' and v.value=='n5' for k,v in n1.value));a=node.start_mark.line;b=node.end_mark.line
  if not lines[a].lstrip().startswith('- '):assert lines[a-1].strip()=='-';a-=1
  indent=lines[a][:len(lines[a])-len(lines[a].lstrip())]
  o=copy.deepcopy(find(r,'n5'));items=[v for row in o['children'] for v in row['children']]
  for v in items:
   v['layout']={'shrink':0,'grow':1,'basis':40,'min_height':40,'max_height':2000}
   if v['text']=='Info screen':v['visible_when']='false';count+=1
  o['children']=items;edits.append((a,b,indent+'- '+json.dumps(o)+'\n'))
 else:
  for node in walk(n):
   d={a.value:b for a,b in node.value}
   if d.get('kind') and d['kind'].value=='button' and d.get('text') and d['text'].value=='Info screen':
    assert 'visible_when' not in d;key=next(k for k,v in node.value if k.value=='id');line=key.start_mark.line
    edits.append((line+1,line+1,' '*key.start_mark.column+'visible_when: "false"\n'));count+=1
assert count==7
for a,b,v in sorted(edits,reverse=True):lines[a:b]=[v]
q=''.join(lines);y=yaml.safe_load(q)
def bt(n):
 if isinstance(n,dict):return ([n] if n.get('kind')=='button' else [])+sum((bt(v) for v in n.values()),[])
 if isinstance(n,list):return sum((bt(v) for v in n),[])
 return []
for r,t in zip([x['root']]+[v['root'] for v in x['variants']],[y['root']]+[v['root'] for v in y['variants']]):
 for a,b in zip(bt(r),bt(t)):
  assert {k:v for k,v in a.items() if k not in ('layout','visible_when')}=={k:v for k,v in b.items() if k not in ('layout','visible_when')}
  assert a.get('visible_when')==b.get('visible_when') or (a.get('text')=='Info screen' and b.get('visible_when')=='false')
pathlib.Path('docs/research/shift-notes-iris-20261224/NB2-marlin-main-candidate.yaml').write_text(q)
