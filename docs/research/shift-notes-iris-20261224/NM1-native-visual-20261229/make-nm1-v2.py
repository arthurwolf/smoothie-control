import yaml,pathlib,copy
p=pathlib.Path('examples/interface-sets/universal-large/settings.yaml');s=p.read_text(); lines=s.splitlines(keepends=True); tree=yaml.compose(s)
def val(n,k):return next(v for a,v in n.value if a.value==k)
def find(n,i):
 if isinstance(n,yaml.MappingNode):
  try:
   if val(n,'id').value==i:return n
  except StopIteration:pass
  for k,v in n.value:
   r=find(v,i)
   if r:return r
 elif isinstance(n,yaml.SequenceNode):
  for v in n.value:
   r=find(v,i)
   if r:return r
def blocks(n):
 seq=val(n,'children');items=seq.value; result={}
 for j,c in enumerate(items):
  start=c.start_mark.line-1
  assert lines[start].strip()=='-'
  end=items[j+1].start_mark.line-1 if j+1<len(items) else c.end_mark.line
  result[val(c,'id').value]=''.join(lines[start:end])
 return result,(items[0].start_mark.line-1,items[-1].end_mark.line)
root=val(tree,'root');variants=val(tree,'variants').value
patches=[]
for root_id,parent,ids in [('root',find(root,'n21'),['n22','n23','n40','n37','n41','n33','n39','n34','n26','n27','n30','n31','ethernet-settings','raspberry-login-settings','n32','n38']),('compact',find(val(variants[1],'root'),'n5'),['n6','n7','n24','n21','n25','n17','n23','n18','n10','n11','n14','n15','ethernet-settings','raspberry-login-settings','n16','n22'])]:
 b,range_=blocks(parent);assert set(ids)==set(b);new=''.join(b[i] for i in ids).replace('text: "Service and reference"','text: "More tools"').replace('text: "Connection and health"','text: "Machine and tools"').replace('text: "Panel and network"','text: "This panel"');patches.append((*range_,new))
r=val(variants[0],'root'); groups=find(r,'settings_groups'); gb,gr=blocks(groups); panel,p_range=blocks(find(r,'panel_links'));machine,m_range=blocks(find(r,'machine_links'))
pm=['panel_links.title','n27','n30','n31','ethernet-settings','raspberry-login-settings','n32','n38']; mm=['machine_links.title','n23','n40','n37','n41','n39','n34'];assert set(pm+mm)==set(panel)|set(machine)
allb=panel|machine; ptext=''.join(allb[i] for i in pm).replace('text: "Panel and connection"','text: "This panel"'); mtext=''.join(allb[i] for i in mm)
gstart=gr[0]; ps,pe=p_range;ms,me=m_range; assert ps<ms
pg=''.join(lines[gstart:ps])+ptext+''.join(lines[pe:ms]);# includes machine heading before children; use original exact boundaries
pstart=find(r,'panel_links').start_mark.line-1;mstart=find(r,'machine_links').start_mark.line-1
new=''.join(lines[mstart:ms])+mtext+''.join(lines[me:gr[1]])+''.join(lines[pstart:ps])+ptext+''.join(lines[pe:mstart])
patches.append((*gr,new))
for a,b,new in sorted(patches,reverse=True):lines[a:b]=[new]
c=''.join(lines);ca=yaml.safe_load(c);ba=yaml.safe_load(s)
def buttons(n):
 if isinstance(n,dict):
  out=[]
  if n.get('kind') in ('button','menu_link'):out.append(n)
  for v in n.values():out+=buttons(v)
  return out
 if isinstance(n,list):return sum((buttons(v) for v in n),[])
 return []
for a,b in zip([ba['root']]+[v['root'] for v in ba['variants']],[ca['root']]+[v['root'] for v in ca['variants']]):
 assert sorted(buttons(a),key=lambda d:d['id'])==sorted(buttons(b),key=lambda d:d['id'])
pathlib.Path('docs/research/shift-notes-iris-20261224/NM1-settings-v2-candidate.yaml').write_text(c)
