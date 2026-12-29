from pathlib import Path
import json
exec(Path('/media/arthur/tmp/iris-shift-notes-audit-20261224/iris-build-stories-r16.py').read_text().split("M='shared/machine-v1/'")[0])
M='shared/machine-v1/';T=M+'common/tune.yaml';O=M+'overrides/without-extruder/override-adjust.yaml'
def ck(text,**k):return dict(kind='check',text=text,**k)
def go(to,label=None,param=None):return dict(kind='nav',path=to,label=label,param=param)
def f(extra,axes='XYZ'):return dict(mode='running',status='Run',modal='G54',axes=list(axes),probe=False,homing='',endstops='',extra=extra)
def flow(v):
 label='Adjust feed %' if v is None else 'Feed '+str(v)+'% · Edit'
 return [go('job.yaml','Job'),go(T,'Tune'),ck(['Tune job',label],feed_observed=v),go(O,label,{'override':'feed'}),ck(['Feed','Not available on this controller','Now · '+('no reading' if v is None else str(v)+'%')],feed_observed=v)]
cases=[
 ('cnc-feed-75','cnc','panel-landscape','Reported 75% feed override is distinct from disabled editing',f('|F:800,75'),flow(75)),
 ('lathe-feed-125','lathe','panel-portrait','Reported 125% feed override without authorization to alter it',f('|F:900,125','XZ'),flow(125)),
 ('plotter-feed-unknown','plotter','esp-square','Missing feed override remains unknown',f('','XY'),flow(None)),
 ('cnc-feed-duplicate','cnc','wide','Conflicting feed fields remain unknown without silently choosing one',f('|F:800,75|F:900,125'),flow(None)),
 ('cnc-feed-three-fields','cnc','small-panel','Three-field report uses the final value rather than commanded feed',f('|F:800,1200,95'),flow(95)),
]

out=[]
def edge(f,p,a,b,ret=None,label=None,param=None):
 ids,src,sha=nav(f,a,b,p);target=ret or resolved(f,b)
 if param is not None:
  pp,y=get(f,a);chosen=set()
  def visit(n):
   if not isinstance(n,dict):return
   if n.get('id') in ids:
    e=n.get('events',{}).get('activate',[])
    if len(e)==1 and e[0].get('kind')=='navigate' and e[0].get('arguments')==param:chosen.add(n['id'])
   for x in n.get('children',[]):visit(x)
  for r in [y['root']]+[v['root'] for v in y.get('variants',[]) if 'root'in v]:visit(r)
  assert chosen,(f,a,b,param);ids=sorted(chosen)
 t,_=get(f,target)
 return dict(**{'from':a,'to':target,'action':b,'node_ids':ids,'source':src,'source_sha256':sha,'target_source':str(t),'target_sha256':sh(t),'param':param,'label':label})
for id,fam,preset,title,fixture,actions in cases:
 try:
  stack=['home.yaml'];q=[]
  for action in actions:
   a=dict(action);cur=stack[-1]
   if a['kind']=='nav':
    x=edge(fam,preset,cur,a['path'],label=a['label'],param=a['param']);stack.append(x['to']);a['edge']=x
   else:
    p,_=get(fam,cur);a.update(path=cur,source=str(p),source_sha256=sh(p))
   q.append(a)
  ret=[edge(fam,preset,a,'back',ret=b,label='Back') for a,b in zip(stack[:0:-1],stack[-2::-1])]
  out.append(dict(id=id,family=fam,preset=preset,title=title,fixture='read-only-reported-feed-override',profile=fixture,route=[],actions=q,returns=ret))
 except Exception as e:print('SOURCE BLOCK',id,e)
print('planned',len(out));Path('/media/arthur/tmp/iris-shift-notes-audit-20261224/iris-stories-r23-plan.json').write_text(json.dumps(out,indent=2))
