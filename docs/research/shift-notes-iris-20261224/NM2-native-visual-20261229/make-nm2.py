import yaml,pathlib,json,copy
base=pathlib.Path('examples/interface-sets/universal-large')
p=base/'workspace-guide.yaml';orig=p.read_text();lines=orig.splitlines(keepends=True);tree=yaml.compose(orig);d=yaml.safe_load(orig)
def find(n,i):
 if isinstance(n,dict):
  if n.get('id')==i:return n
  for v in n.values():
   if a:=find(v,i):return a
 elif isinstance(n,list):
  for v in n:
   if a:=find(v,i):return a
def get(n,k):return next(v for a,v in n.value if a.value==k)
def findnode(n,i):
 if isinstance(n,yaml.MappingNode):
  try:
   if get(n,'id').value==i:return n
  except StopIteration:pass
  for a,v in n.value:
   if t:=findnode(v,i):return t
 elif isinstance(n,yaml.SequenceNode):
  for v in n.value:
   if t:=findnode(v,i):return t
ref=[('settings','n40','common_console'),('health-center','n10','common_alarms'),('health-center','n12','common_files'),('coordinate-center','n24','common_axes')]
short=[]
for f,i,name in ref:
 n=copy.deepcopy(find(yaml.safe_load((base/(f+'.yaml')).read_text())['root'],i))
 assert n['events']['activate'][0]['kind']=='navigate'
 n['id']=name;n['layout']={'grow':1,'basis':0,'shrink':0,'min_width':0,'min_height':43};n['wrap']='word';n['text_align']='start';short.append(n)
def row(i,items):return {'kind':'container','id':i,'layout':{'direction':'row','height':46,'shrink':0,'gap':5},'style':{'background':'transparent'},'children':items}
def header(i,text):return {'kind':'text','id':i,'text':text,'layout':{'height':'auto','shrink':0},'style':{'foreground':'foreground','background':'transparent','text_role':'body'}}
patch=[]
for root,node,ident in [(d['root'],get(tree,'root'),'n21'),(d['variants'][0]['root'],get(get(tree,'variants').value[0],'root'),'n5')]:
 n=copy.deepcopy(find(root,ident));yn=findnode(node,ident);children=n['children']
 old=children[0];old['layout']={'gap':5,'shrink':0,'height':'auto'}
 for gr in old['children']:gr['layout']={'direction':'row','gap':5,'height':46,'shrink':0}
 children[1]['layout']={'height':46,'shrink':0}
 n['children']=[header('common_tasks_title','Common tasks'),row('common_tasks_1',short[:2]),row('common_tasks_2',short[2:]),header('task_groups_title','Task groups'),*children]
 start=yn.start_mark.line;end=yn.end_mark.line; indentation=' '*yn.start_mark.column
 if lines[start].lstrip().startswith('- '): start_=start
 else:
  assert lines[start-1].strip()=='-'
  start_=start-1
 patch.append((start_,end,indentation[:-2]+'- '+json.dumps(n,ensure_ascii=False)+'\n'))
for a,b,t in sorted(patch,reverse=True):lines[a:b]=[t]
candidate=''.join(lines);parsed=yaml.safe_load(candidate)
# Verify all existing action objects exact (layout only not action).
def buttons(n):
 if isinstance(n,dict):return ([n] if n.get('kind') in ('button','menu_link') else [])+sum((buttons(v) for v in n.values()),[])
 if isinstance(n,list):return sum((buttons(v) for v in n),[])
 return []
for old,new in zip([d['root'],d['variants'][0]['root']],[parsed['root'],parsed['variants'][0]['root']]):
 a={v['id']:v for v in buttons(old)};b={v['id']:v for v in buttons(new)}
 assert set(b)-set(a)=={v['id'] for v in short}
 for i,v in a.items():assert {k:x for k,x in v.items() if k!='layout'}=={k:x for k,x in b[i].items() if k!='layout'}
pathlib.Path('docs/research/shift-notes-iris-20261224/NM2-direct-tasks-candidate.yaml').write_text(candidate)
