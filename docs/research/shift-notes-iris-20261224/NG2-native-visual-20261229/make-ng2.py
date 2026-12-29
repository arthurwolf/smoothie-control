import pathlib,yaml
p=pathlib.Path('examples/interface-sets/smoothie-glcd/main.yaml');s=p.read_text();lines=s.splitlines(keepends=True);tree=yaml.compose(s);x=yaml.safe_load(s)
def get(n,k):return next(v for a,v in n.value if a.value==k)
def walk(n):
 if isinstance(n,yaml.MappingNode):
  yield n
  for a,b in n.value:yield from walk(b)
 elif isinstance(n,yaml.SequenceNode):
  for b in n.value:yield from walk(b)
edits=[];btn=rows=0
for n in walk(tree):
 cols={k.value:v for k,v in n.value};kind=cols.get('kind');text=cols.get('text');guard=None
 if kind and kind.value=='button' and text and text.value in ('Watch','Custom · empty'):
  assert 'visible_when' not in cols;guard='false';btn+=1
 if kind and kind.value=='container' and cols.get('id') and cols['id'].value=='prow3' and 'children' in cols:
  texts=[get(c,'text').value for c in cols['children'].value]; 
  if set(texts) in ({'Filament','Custom · empty'},{'Extruder','Custom · empty'}):
   assert 'visible_when' not in cols;guard='machine.interface_profile.extruder == true';rows+=1
 if guard is not None:
  key=next(k for k,v in n.value if k.value=='id');line=key.start_mark.line;assert lines[line].strip().startswith('id:');edits.append((line+1,' '*key.start_mark.column+'visible_when: "'+guard+'"\n'))
assert btn==14 and rows==4
for i,l in sorted(edits,reverse=True):lines[i:i]=[l]
q=''.join(lines);y=yaml.safe_load(q);counts=[0,0]
def restore(n):
 if isinstance(n,dict):
  if n.get('kind')=='button' and n.get('text') in ('Watch','Custom · empty') and n.get('visible_when')=='false':del n['visible_when'];counts[0]+=1
  if n.get('id')=='prow3' and n.get('visible_when')=='machine.interface_profile.extruder == true':del n['visible_when'];counts[1]+=1
  for v in n.values():restore(v)
 elif isinstance(n,list):
  for v in n:restore(v)
restore(y);assert y==x and counts==[14,4];pathlib.Path('docs/research/shift-notes-iris-20261224/NG2-glcd-main-no-empty-candidate.yaml').write_text(q)
