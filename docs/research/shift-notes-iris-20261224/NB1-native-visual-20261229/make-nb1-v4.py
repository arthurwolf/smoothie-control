import pathlib,yaml,json,copy
p=pathlib.Path('examples/interface-sets/marlin/home.yaml');s=p.read_text();lines=s.splitlines(keepends=True);t=yaml.compose(s);x=yaml.safe_load(s)
def get(n,k):return next(v for a,v in n.value if a.value==k)
def find(n,i):
 if isinstance(n,dict):
  if n.get('id')==i:return n
  for v in n.values():
   if q:=find(v,i):return q
 elif isinstance(n,list):
  for v in n:
   if q:=find(v,i):return q
def text(i,label,role,expr=None):
 n={'kind':'text','id':i,'text':label,'wrap':'word','layout':{'height':'auto','shrink':0},'style':{'text_role':role,'foreground':'foreground','background':'transparent'}}
 if expr:n['bindings']={'text':expr}
 return n
def position(a):
 k=f'((machine.configured_axes ?? null) == null ? "{a.lower()}" : machine.configured_axes.{a})';m=f'at(machine.work_axes, {k})';v=f'(at({m}, "value") ?? null)';u=f'(at({m}, "unit") ?? "")';q=f'(at({m}, "validity") ?? "")'
 return f'{q} == "stale" ? "Stale" : {q} != "known" || {v} == null ? "No reading" : ({u} == "mm" || {u} == "inch" || {u} == "in") ? concat(text({v}), " ", {u}) : "Unit unknown"'
def heat(out):
 m=f'at(machine.temperatures, machine.interface_profile.{out})';v=f'(at({m}, "value") ?? null)';u=f'(at({m}, "unit") ?? "")';q=f'(at({m}, "validity") ?? "")'
 return f'{q} == "stale" ? "Stale" : {q} != "known" || {v} == null ? "No reading" : {u} == "celsius" ? concat(text({v}), " °C") : "Unit unknown"'
def cell(i,label,expr,vis=None):
 n={'kind':'container','id':i,'layout':{'gap':2,'padding':6,'height':'auto','shrink':0},'style':{'background':'surface','radius':8},'children':[text(i+'-label',label,'caption'),text(i+'-value','No reading','section',expr)]}
 if vis:n['visible_when']=vis
 return n
v=copy.deepcopy(next(v for v in x['variants'] if v.get('max_width')==319));v.update({'shape':'rect','min_height':640,'min_width':172,'max_width':220,'priority':28})
r=v['root'];body=find(r,'n5');state=find(r,'n6');job=find(r,'n7');state['text_align']='start'
work={'kind':'container','id':'watch-work','layout':{'gap':3,'height':'auto','shrink':0},'style':{'background':'transparent'},'children':[text('watch-work-title','Work position','body')]+[text('watch-pos-'+a,a+' No reading','body',f'concat("{a} ", ({position(a)}))') for a in 'XYZ']}
parts=[f'(at(machine.work_axes, ((machine.configured_axes ?? null) == null ? "{a.lower()}" : machine.configured_axes.{a})) ?? null)' for a in "XYZ"]
present=" || ".join(f"{v} != null" for v in parts)
absent=" && ".join(f"{v} == null" for v in parts)
work['visible_when']=present
missingwork=text('watch-work-unknown','Work: No reading','caption');missingwork['visible_when']=absent
heatgroup={'kind':'container','id':'watch-heaters','layout':{'gap':4,'height':'auto','shrink':0},'style':{'background':'transparent'},'visible_when':'machine.interface_profile.extruder == true || machine.interface_profile.heated_bed == true','children':[text('watch-heaters-title','Temperatures','body'),cell('watch-hotend','Hotend',heat('hotend_output'),'machine.interface_profile.extruder == true'),cell('watch-bed','Bed',heat('bed_output'),'machine.interface_profile.heated_bed == true')]}
unknownheat=text('watch-heaters-unknown','Heaters not reported','caption');unknownheat['visible_when']='(machine.interface_profile.status ?? "unknown") != "ready"'
oldstate=find(job,'n10')['bindings']['text'];report=text('watch-reported-job','Reported job · Not reported','body',f'({oldstate}) == "Not reported" ? "Job not reported" : concat("Reported job · ", ({oldstate}))')
active='machine.job.state == "starting" || machine.job.state == "running" || machine.job.state == "pause_requested" || machine.job.state == "paused" || machine.job.state == "resume_requested" || machine.job.state == "suspended" || machine.job.state == "cancelling"'
valid='(machine.job.percent.validity ?? "") == "known" && (machine.job.percent.unit ?? "") == "percent" && machine.job.percent.value != null && machine.job.percent.value >= 0 && machine.job.percent.value <= 100'
progress=text('watch-reported-progress','Reported progress · No reading','body',f'concat("Reported progress · ", ({valid} ? concat(text(machine.job.percent.value), " %") : (machine.job.percent.validity ?? "") == "stale" ? "Stale" : "No reading"))');progress['visible_when']=active
bar=copy.deepcopy(find(job,'n13-progress'));bar['visible_when']=f'({active}) && ({valid})'
file=find(r,'n14');file['visible_when']='machine.job.state == "selected" || ('+active+') || (machine.job.path ?? "") != "" || (machine.job.reported_name ?? "") != ""'
actions=find(r,'watch-actions');actions['layout']={'direction':'column','gap':5,'shrink':0,'grow':1,'basis':84,'min_height':84,'max_height':240}
for a in actions['children']: a['layout']={'height':40,'shrink':0,'grow':1,'basis':40,'min_height':40}
body['children']=[state,work,missingwork,heatgroup,unknownheat,report,progress,bar,file,actions]
# Keep original footer object and all action semantics; append new specific variant only.
seq=get(t,'variants');end=seq.end_mark.line
lines[end:end]=['  - '+json.dumps(v)+'\n']
q=''.join(lines);y=yaml.safe_load(q);assert y['root']==x['root'] and y['variants'][:-1]==x['variants'] and y['extensions']==x['extensions']
pathlib.Path('docs/research/shift-notes-iris-20261224/NB1-marlin-tall-info-v4-candidate.yaml').write_text(q)
