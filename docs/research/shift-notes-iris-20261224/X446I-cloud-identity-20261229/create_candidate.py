import pathlib,re,json,yaml,hashlib,difflib,copy
p=pathlib.Path(__file__).parent
def sha(b):return hashlib.sha256(b).hexdigest()
orig_list=(p/'spindles-exact.yaml').read_text();orig_detail=(p/'spindle-exact.yaml').read_text()
assert sha(orig_list.encode())=='d4b0c84e1ccfd584d34fd8e3f016a68b7891986ef6bf3328c758860f819e8bc9'
assert sha(orig_detail.encode())=='c96d6b5509dad620513f2257748b5a8fadae881edb884cce817838d1aad5d465'
def q(s):return json.dumps(s,ensure_ascii=False)
conn='concat(text(machine.session_id ?? -1), ":", text(machine.connection_epoch ?? 0))'
# Insert exact row-local handoff before existing navigation; no changes to route arguments.
actions=[
 {'kind':'set_state','scope':'session','key':'spindle_choice_slot','value':'$index'},
 {'kind':'set_state','scope':'session','key':'spindle_choice_id','value':{'expr':'$item.id ?? ""'}},
 {'kind':'set_state','scope':'session','key':'spindle_choice_unit','value':{'expr':'$item.unit ?? ""'}},
 {'kind':'set_state','scope':'session','key':'spindle_choice_connection','value':{'expr':conn}},
]
pattern=r'(?m)^( +)-\n\1  kind: "navigate"\n\1  target: "spindle.yaml"\n'
def add(m):
 return ''.join(m.group(1)+'- '+q(a)+'\n' for a in actions)+m.group(0)
candidate_list,n=re.subn(pattern,add,orig_list);assert n==6,n
# The existing default route is intentionally distinct from indexed selection.
default='(parameters.device ?? "-1") == "-1"'
slot='at(machine.devices.spindle_slot, parameters.device ?? "-1")'
live_match=f'((screen.spindle_choice_id ?? "") != "" && (screen.spindle_choice_slot ?? "") == (parameters.device ?? "-1") && ({slot}.id ?? "") == screen.spindle_choice_id && ({slot}.unit ?? "") == (screen.spindle_choice_unit ?? "") && (screen.spindle_choice_connection ?? "") == {conn} && (machine.session_id ?? 0) > 0 && (machine.connection_state ?? "") == "connected" && (machine.interface_profile.status ?? "") == "ready" && machine.interface_profile.spindle == true)'
valid=f'({default} || ((screen.spindle_choice_valid ?? false) == true && {live_match}))'
invalid=f'!({valid})'
newinit='(screen.spindle_choice_initialized ?? false) != true'
fields=['slot','id','unit','connection']
enter=[{'kind':'set_state','scope':'screen','key':'spindle_choice_'+f,'value':{'expr':'session.spindle_choice_'+f+' ?? ""'},'if':newinit} for f in fields]
enter.append({'kind':'set_state','scope':'screen','key':'spindle_choice_valid','value':{'expr':live_match},'if':newinit})
enter += [{'kind':'set_state','scope':'session','key':'spindle_choice_'+f,'value':'','if':newinit} for f in fields]
enter.append({'kind':'set_state','scope':'screen','key':'spindle_choice_initialized','value':True,'if':newinit})
change=[{'id':'retire_spindle_choice','watch':live_match,'initial':True,'then':[{'kind':'set_state','scope':'screen','key':'spindle_choice_valid','value':False,'if':f'!({default}) && (screen.spindle_choice_initialized ?? false) == true && !({live_match})'}]}]
def mp(n):return {k.value:v for k,v in n.value}
def walk(n):
 if isinstance(n,yaml.MappingNode):
  yield n
  for k,v in n.value:yield from walk(v)
 elif isinstance(n,yaml.SequenceNode):
  for x in n.value:yield from walk(x)
top=mp(yaml.compose(orig_detail)); roots=[top['root']]+[mp(x)['root']for x in top['variants'].value]
edits=[]
def add_visible(node,exp):
 d=mp(node);old=d.get('visible_when')
 if old:
  a,b=old.start_mark.index,old.end_mark.index;trail='\n' if orig_detail[a:b].endswith('\n') else ''
  edits.append((a,b,q('('+old.value+') && ('+exp+')')+trail))
 else:
  a=orig_detail.index('\n',node.start_mark.index)+1;indent=' '*node.start_mark.column
  edits.append((a,a,indent+'visible_when: '+q(exp)+'\n'))
def warning_before(node):
 a=node.start_mark.index;line=orig_detail.rfind('\n',0,a)+1;prefix=orig_detail[line:a]
 if '-' in prefix:pos=line;indent=' '*prefix.index('-')
 else:
  end=line-1;pos=orig_detail.rfind('\n',0,end)+1;prior=orig_detail[pos:end];assert prior.strip()=='-',repr(prior);indent=' '*prior.index('-')
 warning=indent+'-\n'+indent+'  kind: "empty_state"\n'+indent+'  id: "spindle_selection_invalid"\n'+indent+'  size: "small"\n'+indent+'  layout: {"grow":1,"basis":0}\n'+indent+'  visible_when: '+q(invalid)+'\n'+indent+'  bindings: {"title":"\\\"Spindle selection changed — go back\\\""}\n'
 edits.append((pos,pos,warning))
for ri,r in enumerate(roots):
 allnodes=list(walk(r)); by_id={mp(n)['id'].value:n for n in allnodes if 'id' in mp(n)}
 # Body directly contains known unavailable component; feedback separate. Preserve all footer nodes.
 body=next(n for n in allnodes if 'children' in mp(n) and any(isinstance(ch,yaml.MappingNode) and mp(ch).get('id') and mp(ch)['id'].value=='spindle_unavailable' for ch in mp(n)['children'].value))
 fb=by_id['n4' if ri==4 else 'n5']
 assert mp(fb).get('visible_when')
 add_visible(body,valid);add_visible(fb,valid);warning_before(body)
 # Explicit selected-device route must not forward to default-only precision editor.
 for n in allnodes:
  d=mp(n)
  if d.get('kind') and d['kind'].value=='button' and d.get('text') and d['text'].value in ['Spindle 0–1','Spindle RPM']:
   assert 'output-setpoint.yaml' in orig_detail[n.start_mark.index:n.end_mark.index]
   add_visible(n,default)
# Insert new lifecycle entries before extensions; no preexisting lifecycle.
assert 'on_enter' not in top and 'on_change' not in top
ext=top['extensions'].start_mark.index
# mapping value starts after key, find key line from text.
pos=orig_detail.rfind('\nextensions:',0,ext)+1;assert orig_detail[pos:].startswith('extensions:')
lifecycle='on_enter:\n'+''.join(' - '+q(x)+'\n' for x in enter)+'on_change:\n'+''.join(' - '+q(x)+'\n' for x in change)
edits.append((pos,pos,lifecycle))
candidate_detail=orig_detail
for a,b,s in sorted(edits,reverse=True):candidate_detail=candidate_detail[:a]+s+candidate_detail[b:]
# Prove exact machine_request objects (all fields, conditions, payloads), all original navigation
# events and existing root requires remain byte-semantically unchanged in detail.
def objects(d,kind):
 arr=[]
 def go(x):
  if isinstance(x,dict):
   if x.get('kind')==kind:arr.append(x)
   for v in x.values():go(v)
  elif isinstance(x,list):
   for y in x:go(y)
 go(d);return arr
a,b=yaml.safe_load(orig_detail),yaml.safe_load(candidate_detail)
assert a['requires']==b['requires'] and a['parameters']==b['parameters']
assert objects(a,'machine_request')==objects(b,'machine_request')
assert objects(a,'navigate')==objects(b,'navigate')
assert objects(yaml.safe_load(orig_list),'navigate')==objects(yaml.safe_load(candidate_list),'navigate')
for nm,old,new in [('spindles',orig_list,candidate_list),('spindle',orig_detail,candidate_detail)]:
 (p/(nm+'-candidate.yaml')).write_text(new)
 print(nm,sha(new.encode()))
patch=''.join(''.join(difflib.unified_diff(old.splitlines(True),new.splitlines(True),fromfile='a/examples/interface-sets/universal-small/'+nm+'.yaml',tofile='b/examples/interface-sets/universal-small/'+nm+'.yaml')) for nm,old,new in [('spindles',orig_list,candidate_list),('spindle',orig_detail,candidate_detail)])
(p/'X446I-fail-closed-selection.patch').write_text(patch)
print('patch',sha(patch.encode()),'machine action definitions identical',len(objects(a,'machine_request')),'nav identical',len(objects(a,'navigate')))
