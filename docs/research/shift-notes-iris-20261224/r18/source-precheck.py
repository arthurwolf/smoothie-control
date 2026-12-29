from pathlib import Path
import json
exec(Path('/media/arthur/tmp/iris-shift-notes-audit-20261224/iris-build-stories-r16.py').read_text().split("M='shared/machine-v1/'")[0])
W='shared/device-v1/responsive/wifi.yaml';N='shared/device-v1/responsive/wifi-networks.yaml'
def act(kind,**kw):return dict(kind=kind,**kw)
scan=act('scan');back=act('backscan');rescan=act('rescan')
def select(i,ssid,state):return act('select',index=i,ssid=ssid,state=state)
def cmd(id,state):return act('command',id=id,state=state)
def text(id,value,state):return act('text',id=id,value=value,state=state)
def test(result):return act('test',result=result)
def toggle(v):return act('toggle',value=v)
def clear():return cmd('wifi_forget','no_credentials')
cases=[
('cnc-scan-rescan','cnc','panel-landscape','Scan, verify six synthetic networks, rescan and back out without selecting',[scan,rescan,back]),
('lathe-secure-no-details','lathe','panel-portrait','Choose a secured synthetic network with no password, observe prompt, clear',[scan,select(0,'Workshop WiFi','no_credentials'),clear()]),
('laser-open-connect','laser','esp-square','Choose an open synthetic Guest network, verify online, disconnect',[scan,select(1,'Guest','connected'),cmd('wifi_disconnect','disconnected'),clear()]),
('plotter-test-offline','plotter','long-bar-landscape','Test Wi-Fi with no network selected, verify simulated offline result',[test('failure')]),
('cnc-radio-off-on','cnc','small-panel','Turn simulated Wi-Fi off and on; the independent synthetic controller stays connected',[toggle(False),toggle(True)]),
('lathe-open-reconnect','lathe','wide','Open network connection, pause, resume and clear entered details',[scan,select(1,'Guest','connected'),cmd('wifi_disconnect','disconnected'),cmd('wifi_connect','connected'),clear()]),
('laser-online-test','laser','panel-landscape','Select open Cafe Free; verify simulated internet test success and clean up',[scan,select(4,'Cafe Free','connected'),test('success'),clear()]),
('plotter-choose-other','plotter','long-bar-portrait','Switch between two open synthetic SSIDs and confirm new identity',[scan,select(1,'Guest','connected'),scan,select(4,'Cafe Free','connected'),clear()]),
('cnc-secure-demo','cnc','esp-square','Enter a fixed invented demo passphrase in synthetic secure-network preview, then clear it',[scan,select(0,'Workshop WiFi','no_credentials'),text('wifi_password','demo-only-123','connected'),clear()]),
('laser-unknown-ssid','laser','144p','Type invented nonexistent synthetic SSID, verify not-found state and clear',[text('wifi_ssid','ExampleMissing','failed'),clear()]),
('plotter-scan-while-off','plotter','panel-portrait','Turn simulated Wi-Fi off, inspect scan view, return and restore Wi-Fi',[toggle(False),act('scanoff'),back,toggle(True)]),
('lathe-radio-recover','lathe','small-panel','Select open network, turn radio off then on; saved synthetic network reconnects',[scan,select(1,'Guest','connected'),toggle(False),toggle(True),clear()]),
]
def edge(fam,preset,a,b,ret=None):
 ids,p,sha=nav(fam,a,b,preset);t=ret or resolved(fam,b);f,_=get(fam,t);return dict(**{'from':a,'to':t,'action':b,'node_ids':ids,'source':p,'source_sha256':sha,'target_source':str(f),'target_sha256':sh(f)})
allowed={'wifi.enabled','wifi.ssid','wifi.password','network.scan','network.connect','network.disconnect','network.test'}
def prove(fam,route,a):
 p,y=get(fam,route);id={'scan':'wifi_scan','scanoff':'wifi_scan','rescan':'networks_rescan','backscan':'shared_back','select':'network_slot_'+str(a.get('index')),'toggle':'wifi_enabled'}.get(a['kind'],a.get('id') or 'wifi_test')
 found=[]
 def walk(n):
  if isinstance(n,dict):
   if n.get('id')==id:found.append(n)
   for x in n.get('children',[]):walk(x)
 for r in [y['root']]+[v['root'] for v in y.get('variants',[]) if 'root'in v]:walk(r)
 assert found,(route,id)
 for n in found:
  es=[e for x in n.get('events',{}).values() for e in x]
  assert es and all(e['kind']=='set_setting' and e['key'] in allowed or e['kind']=='set_state' and e.get('scope')=='session' and e.get('key')=='return_focus' or e['kind']=='back' or e['kind']=='navigate' and e.get('target')==N for e in es),(route,id,es)
 return dict(id=id,source=str(p),source_sha256=sh(p),authored_matches=len(found),path=route)
out=[]
for id,fam,preset,title,acts in cases:
 try:
  go=[edge(fam,preset,'home.yaml','settings.yaml'),edge(fam,preset,'settings.yaml',W)];cur=W;q=[]
  for a in acts:
   p=prove(fam,cur,a);q.append(dict(a,**p) if 'id' not in a else dict(a,**{k:v for k,v in p.items() if k!='id'}))
   if a['kind'] in ('scan','scanoff'):cur=N
   elif a['kind'] in ('select','backscan'):cur=W
  assert cur==W
  ret=[edge(fam,preset,W,'back','settings.yaml'),edge(fam,preset,'settings.yaml','back','home.yaml')]
  out.append(dict(id=id,family=fam,preset=preset,title=title,fixture='synthetic-network-preview',route=go,returns=ret,actions=q,file_path=W))
 except Exception as e:print('SOURCE PRECHECK BLOCK',id,e)
print('plans',len(out));Path('/media/arthur/tmp/iris-shift-notes-audit-20261224/iris-stories-r18-plan.json').write_text(json.dumps(out,indent=2))
