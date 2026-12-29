import yaml,pathlib,copy,json
p=pathlib.Path('examples/interface-sets/universal-large/home.yaml');s=p.read_text();lines=s.splitlines(keepends=True);t=yaml.compose(s);x=yaml.safe_load(s)
def get(n,k):return next(v for a,v in n.value if a.value==k)
def f(n,i):
 if isinstance(n,dict):
  if n.get('id')==i:return n
  for v in n.values():
   if q:=f(v,i):return q
 elif isinstance(n,list):
  for v in n:
   if q:=f(v,i):return q
v=copy.deepcopy(x['variants'][2]);assert v['priority']==110 and 'machine.interface_profile.cnc == true' in v['when']
v.update({'min_width':1200,'min_height':700,'shape':'rect','priority':160})
r=v['root'];body=f(r,'n21');primary=f(r,'prow1');secondary=f(r,'n27');secondary['children'].remove(primary);body['children'].insert(0,primary)
primary['layout'].update({'basis':108,'min_height':108,'max_height':128,'grow':0})
for label,value in [('n29','n30'),('n32','n33'),('n35','n36')]:
 a=f(primary,label);b=f(primary,value);a['style']['text_role']='large_caption';b['style']['text_role']='large_section';b['wrap']='word';b['max_lines']=2
for i in ('n28','n31','n34'):f(primary,i)['layout']['padding']={'top':8,'right':10,'bottom':8,'left':10}
seq=get(t,'variants');end=seq.end_mark.line;lines[end:end]=[' - '+json.dumps(v,separators=(',',':'))+'\n'];old=seq.value[2];a=old.start_mark.line-1;b=old.end_mark.line;assert lines[a].strip()=='-';lines[a:b]=[' - '+json.dumps(x['variants'][2],separators=(',',':'))+'\n']
q=''.join(lines);y=yaml.safe_load(q);assert y['root']==x['root'] and y['variants'][:-1]==x['variants'] and y['extensions']==x['extensions']
pathlib.Path('docs/research/shift-notes-iris-20261224/NY1-desktop-cnc-readouts-v2-candidate.yaml').write_text(q)
