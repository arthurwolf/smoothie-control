import yaml,pathlib,json,copy
p=pathlib.Path('examples/interface-sets/smoothie-glcd/home.yaml');s=p.read_text();lines=s.splitlines(keepends=True);t=yaml.compose(s);x=yaml.safe_load(s)
def g(n,k):return next(v for a,v in n.value if a.value==k)
def fn(n,i):
 if isinstance(n,yaml.MappingNode):
  try:
   if g(n,'id').value==i:return n
  except StopIteration:pass
  for a,v in n.value:
   if t:=fn(v,i):return t
 elif isinstance(n,yaml.SequenceNode):
  for v in n.value:
   if t:=fn(v,i):return t
def fo(n,i):
 if isinstance(n,dict):
  if n.get('id')==i:return n
  for v in n.values():
   if t:=fo(v,i):return t
 elif isinstance(n,list):
  for v in n:
   if t:=fo(v,i):return t
def txt(i,label,role,bind=None):
 a={'kind':'text','id':i,'text':label,'wrap':'word','layout':{'height':'auto','shrink':0},'style':{'text_role':role,'foreground':'foreground','background':'transparent'}}
 if bind:a['bindings']={'text':bind}
 return a
def axis(a):
 k=f'((machine.configured_axes ?? null) == null ? "{a.lower()}" : machine.configured_axes.{a})'
 m=f'at(machine.work_axes, {k})';v=f'(at({m}, "value") ?? null)';u=f'(at({m}, "unit") ?? "")';q=f'(at({m}, "validity") ?? "")'
 return f'{q} == "stale" ? "Stale" : {q} != "known" || {v} == null ? "No reading" : ({u} == "mm" || {u} == "inch" || {u} == "in") ? concat(text({v}), " ", {u}) : "Unit unknown"'
cells=[]
for a in 'XYZ':
 cells.append({'kind':'container','id':'watch-pos-'+a,'layout':{'gap':2,'padding':5,'grow':1,'basis':0,'shrink':0,'min_width':0},'style':{'background':'surface','radius':8},'children':[txt('watch-axis-'+a,a,'caption'),txt('watch-value-'+a,'No reading','section',axis(a))]})
row={'kind':'container','id':'watch-position','layout':{'gap':5,'height':'auto','shrink':0},'style':{'background':'transparent'},'children':[txt('watch-position-title','Work position','body'),{'kind':'container','id':'watch-position-row','layout':{'direction':'row','gap':6,'height':'auto','shrink':0},'style':{'background':'transparent'},'children':cells}]}
active='machine.job.state == "starting" || machine.job.state == "running" || machine.job.state == "pause_requested" || machine.job.state == "paused" || machine.job.state == "resume_requested" || machine.job.state == "suspended" || machine.job.state == "cancelling"'
valid='(machine.job.percent.validity ?? "") == "known" && (machine.job.percent.unit ?? "") == "percent" && machine.job.percent.value != null && machine.job.percent.value >= 0 && machine.job.percent.value <= 100'
edits=[]
for rr,nn in [(x['root'],g(t,'root')),(x['variants'][0]['root'],g(g(t,'variants').value[0],'root'))]:
 j=copy.deepcopy(fo(rr,'n7'));prow=fo(j,'prow1');j['layout']['grow']=0;prow['layout']['grow']=0;fo(j,'n9')['text']='Reported job';fo(j,'n12')['text']='Reported progress';fo(j,'n11')['visible_when']=active
 fo(j,'n13')['bindings']['text']=f'{valid} ? concat(text(machine.job.percent.value), " %") : (machine.job.percent.validity ?? "") == "stale" ? "Stale" : "No reading"';fo(j,'n13-progress')['visible_when']=valid
 wide=rr is x['variants'][0]['root']
 for item in (j,prow):item['layout']['basis']=74 if wide else 62;item['layout']['min_height']=74 if wide else 62
 if wide:fo(j,'n10')['style']['text_role']='compact_title'
 for i in ('n8','n11'):fo(j,i)['layout']['padding']={'top':4,'bottom':4,'left':8,'right':8}
 n=fn(nn,'n7');a=n.start_mark.line;b=n.end_mark.line
 if not lines[a].lstrip().startswith('- '):assert lines[a-1].strip()=='-';a-=1
 indent=lines[a][:len(lines[a])-len(lines[a].lstrip())];edits.append((a,b,indent+'- '+json.dumps(row)+'\n'+indent+'- '+json.dumps(j)+'\n'))
for a,b,v in sorted(edits,reverse=True):lines[a:b]=[v]
out=''.join(lines);parsed=yaml.safe_load(out);assert len(parsed['variants'])==len(x['variants']);assert parsed['variants'][1:]==x['variants'][1:]
pathlib.Path('docs/research/shift-notes-iris-20261224/NG1-glcd-watch-v3-candidate.yaml').write_text(out)
