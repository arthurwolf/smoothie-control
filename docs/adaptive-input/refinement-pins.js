/* Latest-chapter GPIO picker. Source-qualified data; page-local assignment only. */
(() => {
'use strict';
const {Demo,element}=window.AdvancedInput;
const {parse,serialize}=window.AdvancedPins;
const data=window.RefinementPinData;
const active=demo=>demo.root.dataset.refinement==='true';
const previous_editor=Demo.prototype.pin_editor;
const previous_open=Demo.prototype.open_pin;
const previous_board=Demo.prototype.board_map;
const previous_cancel=Demo.prototype.cancel;
const lookup=ref=>data.connectors.find(connector=>connector.ref===ref);
/** Reject unknown, rail-tied and firmware/peripheral-reserved MCU identities. */
function resolve(value){
 const pin=parse(value);
 if(!pin.ok)return pin;
 if(pin.nc)return pin;
 const gpio='P'+pin.port+pin.number,record=data.pins[gpio];
 if(!record)return {ok:false,error:gpio+' is not a GPIO identity in this board snapshot.'};
 if(record.reserved)return {ok:false,error:gpio+' is dedicated, rail-tied or reserved in this board snapshot.'};
 return pin;
}
function initialize(demo){
 if(demo.state.pin)return demo.state.pin;
 const original=demo.state.draft||'nc';
 demo.state.pin={value:parse(original).ok?parse(original):parse('nc'),original,origin:'pin',done:null,region:null,connector:null,page:0};
 return demo.state.pin;
}
/** A leaf always opens useful details; informational signals stay unassignable. */
function select(demo,signal,connector){
 const pin=initialize(demo);pin.candidate=signal;pin.connector=connector?.ref||null;pin.info_page=0;
 if(signal.selectable&&resolve(signal.gpio).ok)pin.value=parse(signal.gpio);
 demo.go('pin-info');
}
/** Commit only an eligible GPIO or explicit nc; callback consumers retain ownership. */
function commit(demo){
 const pin=initialize(demo);
 if(pin.candidate&&!pin.candidate.selectable){pin.error='This signal is informational; its GPIO is unavailable for assignment.';demo.render();return;}
 const result=resolve(serialize(pin.value));
 if(!result.ok){pin.error=result.error;demo.render();return;}
 const value=serialize(result),done=pin.done;
 demo.state.draft=value;demo.state.text_return=null;demo.state.number_return=null;
 if(done){delete demo.state.pin;done(value);return;}
 pin.original=value;pin.error='';pin.accepted=value;pin.candidate=null;pin.value=result;
 demo.go('pin-board');demo.state.notice='Pin accepted locally: '+value;demo.render();
}
/** Cancellation never calls the completion callback or changes its saved value. */
function cancel(demo){
 const pin=initialize(demo),original=pin.original,origin=pin.origin;
 demo.state.draft=original;demo.state.text_return=null;demo.state.number_return=null;delete demo.state.pin;
 if(origin==='pin')demo.state.pin={value:parse(original).ok?parse(original):parse('nc'),original,origin:'pin',done:null};
 demo.go(origin==='pin'?'pin-board':origin);
}
function navigate(demo,screen){const pin=initialize(demo);pin.error='';pin.page=0;demo.go(screen);}
function open_region(demo,id){const pin=initialize(demo);pin.region=id;pin.connector=null;navigate(demo,'pin-region');}
function open_connector(demo,ref){const connector=lookup(ref);if(!connector)return;const pin=initialize(demo);pin.region=connector.region;pin.connector=ref;navigate(demo,'pin-connector');}
function button(demo,label,action,parent,class_name=''){
 const node=demo.button(label,action,parent,class_name);node.title=label;return node;
}
/** Explicit pages preserve complete action rows even on 240 px panels. */
function paged(demo,items,render,parent,key='page',limit){
 const pin=initialize(demo),capacity=limit||(demo.size<=320?2:demo.size===480?4:6);
 const pages=Math.max(1,Math.ceil(items.length/capacity));pin[key]=Math.min(pin[key]||0,pages-1);
 const page=pin[key],start=page*capacity;
 parent.style.setProperty('--rp-rows',String(Math.min(capacity,Math.max(1,items.length-start))));
 for(const item of items.slice(start,start+capacity))render(item,parent);
 if(pages>1){
  if(page>0)button(demo,'Previous',()=>{pin[key]=page-1;demo.render();},demo.actions,'rp-page');
  if(page<pages-1)button(demo,'Next '+(page+2)+'/'+pages,()=>{pin[key]=page+1;demo.render();},demo.actions,'rp-page');
 }
 return {page,pages,start,capacity};
}
function find(demo,query){const pin=initialize(demo);pin.query=String(query).trim().toLowerCase();navigate(demo,'pin-search');}
function matching(query){
 const words=String(query).trim().toLowerCase().split(/\s+/).filter(Boolean),results=[];
 for(const connector of data.connectors)for(const signal of connector.signals){
  if(!signal.selectable)continue;
  const text=[connector.name,connector.ref,signal.gpio,signal.net,signal.name].join(' ').toLowerCase();
  if(words.every(word=>text.includes(word)))results.push({connector,signal});
 }
 return results;
}
Demo.prototype.cancel=function(){
 if(!active(this)||!this.state.pin||!['text','review'].includes(this.state.screen))return previous_cancel.call(this);
 const pin=this.state.pin;this.state.draft=pin.original;this.state.text_return=null;this.state.number_return=null;this.go(pin.search_origin||'pin-board');
};
Demo.prototype.open_pin=function(value,done,origin=this.state.screen){
 if(!active(this))return previous_open.call(this,value,done,origin);
 const parsed=parse(value);
 this.state.text_return=null;this.state.number_return=null;
 this.state.pin={value:parsed.ok?parsed:parse('nc'),original:String(value??'nc'),done,origin,region:null,connector:null,page:0,error:parsed.ok?'':parsed.error};
 this.go('pin-board');
};
/** Board hotspots have equivalent hardware-navigable named buttons. */
Demo.prototype.board_map=function(region){
 if(!active(this))return previous_board.call(this,region);
 const svg=document.createElementNS('http://www.w3.org/2000/svg','svg');
 svg.setAttribute('class','rp-board');svg.setAttribute('role','group');svg.setAttribute('aria-label',data.board+' · tap a zone or connector to zoom');
 const area=region?data.regions.find(item=>item.id===region)?.bounds:data.bounds;
 svg.setAttribute('viewBox',(area||data.bounds).join(' '));
 const node=(tag,attributes,text,parent=svg)=>{const child=document.createElementNS(svg.namespaceURI,tag);for(const [name,value]of Object.entries(attributes))child.setAttribute(name,String(value));if(text)child.textContent=text;parent.append(child);return child;};
 const hotspot=(group,label,action)=>{
  group.setAttribute('role','button');group.setAttribute('tabindex','0');group.setAttribute('aria-label',label);
  node('title',{},label,group);
  group.addEventListener('click',event=>{event.stopPropagation();if(this.method==='touch')action();});
  group.addEventListener('keydown',event=>{if(event.key==='Enter'||event.key===' '){event.preventDefault();event.stopPropagation();action();}});
 };
 node('rect',{x:data.bounds[0],y:data.bounds[1],width:data.bounds[2],height:data.bounds[3],rx:2,fill:'#143d36',stroke:'#9bc5ae','stroke-width':.6});
 if(!region)for(const zone of data.regions){
  const group=node('g',{'data-pin-region':zone.id});
  node('rect',{x:zone.bounds[0],y:zone.bounds[1],width:zone.bounds[2],height:zone.bounds[3],fill:'#234e4818',stroke:'#82a79c','stroke-width':.5,'stroke-dasharray':'1 2'},null,group);
  group.addEventListener('click',event=>{event.stopPropagation();if(this.method==='touch')open_region(this,zone.id);});
 }
 for(const part of data.landmarks)node('rect',{x:part.x-4,y:part.y-4,width:8,height:8,fill:'#26343e',stroke:'#6a9c94','stroke-width':.4});
 for(const connector of data.connectors){
  if(region&&connector.region!==region)continue;
  const group=node('g',{'data-pin-connector':connector.ref});
  const available=connector.signals.some(signal=>signal.selectable);
  node('rect',{x:connector.x-3,y:connector.y-3,width:6,height:6,rx:.7,fill:available?'#8ed3a0':'#9eaaae',stroke:'#172c2a','stroke-width':.4},null,group);
  node('text',{x:connector.x+3.4,y:connector.y+1.3,fill:'#f0f8ee','font-size':region?3:2.5},connector.ref,group);
  hotspot(group,connector.name+' · '+connector.ref+(available?' · GPIO available':' · information'),()=>open_connector(this,connector.ref));
 }
 // A distinct on-board zoom handle avoids a connector stealing the center click of a huge region button.
 if(!region)for(const zone of data.regions){
  const handle=node('g',{'data-zone-zoom':zone.id});
  node('rect',{x:zone.bounds[0]+1,y:zone.bounds[1]+1,width:zone.bounds[2]-2,height:8,rx:1,fill:'#28594c',stroke:'#abd8b9','stroke-width':.5},null,handle);
  node('text',{x:zone.bounds[0]+zone.bounds[2]/2,y:zone.bounds[1]+6.2,'text-anchor':'middle',fill:'#eff8ee','font-size':3.3},'Zoom',handle);
  hotspot(handle,'Zoom '+zone.name,()=>open_region(this,zone.id));
 }
 svg.dataset.zoom=region||'board';this.body.append(svg);return svg;
};
Demo.prototype.pin_editor=function(){
 if(!active(this))return previous_editor.call(this);
 const pin=initialize(this),stage=this.state.screen;
 this.device.classList.add('av-pin-device','rp-device');
 this.output.textContent=serialize(pin.value)+(pin.accepted?' · saved locally':' · local draft');
 this.help.textContent=pin.error||this.state.notice||'Prime2660 source snapshot · no machine I/O';
 this.title.textContent='Choose a board signal';
 button(this,'Board',()=>navigate(this,'pin-board'),this.nav);
 button(this,'Find',()=>{
  pin.search_origin=this.state.screen;this.state.draft=pin.query||'';
  this.text('text',query=>{this.state.draft=pin.original;find(this,query);});
 },this.nav);
 button(this,'Signals',()=>find(this,''),this.nav);
 button(this,'Raw',()=>{
  pin.search_origin=this.state.screen;this.state.draft=serialize(pin.value);
  this.text('text',value=>{
   const result=resolve(value);this.state.draft=pin.original;
   if(!result.ok){this.go(pin.search_origin);pin.error=result.error;this.render();return;}
   pin.value=result;if(result.nc){pin.candidate=null;commit(this);return;}
   const gpio='P'+result.port+result.number,record=data.pins[gpio];
   pin.candidate={gpio,net:record.net,name:'MCU signal '+record.net,contact:null,kind:'raw-source-pin',selectable:true,path:['U2 BGA '+record.bga,'net '+record.net]};
   pin.connector=null;pin.info_page=0;this.go('pin-info');
  });
 },this.nav);
 button(this,'Cancel',()=>cancel(this),this.actions);
 if(stage==='pin'||stage==='pin-board'){
  this.body.classList.add('rp-board-screen');this.board_map(null);
  const list=element('div','rp-zones');this.body.append(list);
  for(const region of data.regions){const item=button(this,region.name,()=>open_region(this,region.id),list);item.dataset.pinRegion=region.id;}
  button(this,'Disconnect',()=>{pin.value=parse('nc');pin.candidate=null;commit(this);},this.actions);
 }else if(stage==='pin-region'){
  const region=data.regions.find(item=>item.id===pin.region);this.title.textContent=region.name+' · zoom';
  this.body.classList.add('rp-region-screen');this.board_map(pin.region);
  const list=element('div','rp-connectors');this.body.append(list);
  const matches=data.connectors.filter(connector=>connector.region===pin.region);
  const pagination=paged(this,matches,(connector,parent)=>{
   const item=button(this,connector.name,()=>open_connector(this,connector.ref),parent);item.dataset.pinConnector=connector.ref;
  },list,'page',this.size<=320?2:4);
  this.help.textContent=pin.error||'Connections '+(pagination.start+1)+'–'+Math.min(matches.length,pagination.start+pagination.capacity)+' of '+matches.length+' · tap map to open';
  button(this,'Back',()=>navigate(this,'pin-board'),this.actions);
 }else if(stage==='pin-connector'){
  const connector=lookup(pin.connector);if(!connector){navigate(this,'pin-board');return;}
  this.title.textContent=connector.name;this.output.textContent=connector.ref+' · '+serialize(pin.value);
  this.body.classList.add('rp-connector-screen');
  if(!connector.signals.length){
   const note=element('p','rp-empty',connector.note);this.body.append(note);
   this.help.textContent='No GPIO selection is offered for these contacts.';
  }else{
   const list=element('div','rp-signal-list');this.body.append(list);
   paged(this,connector.signals,(signal,parent)=>{
    const label=signal.gpio+' · '+(signal.kind==='output-control'?'Control GPIO':signal.contact?'Contact '+signal.contact:signal.name)+(signal.selectable?'':' · reserved');
    const item=button(this,label,()=>select(this,signal,connector),parent);item.dataset.pinGpio=signal.gpio;item.dataset.selectable=String(signal.selectable);
   },list);
   this.help.textContent=pin.error||(connector.signals[0].kind==='output-control'?'Control GPIO is separate from switched power contacts.':'Choose a signal for its function and connection details.');
  }
  button(this,'Connections',()=>navigate(this,'pin-region'),this.actions);
 }else if(stage==='pin-search'){
  const results=matching(pin.query||'');this.title.textContent=pin.query?'Pins matching “'+pin.query+'”':'All assignable signals';
  this.body.classList.add('rp-search-screen');const list=element('div','rp-signal-list');this.body.append(list);
  if(!results.length)list.append(element('p','rp-empty','No signal matches. Find accepts GPIO, connector or function names.'));
  const pagination=paged(this,results,({connector,signal},parent)=>{
   const item=button(this,signal.gpio+' · '+connector.name,()=>select(this,signal,connector),parent);item.dataset.pinGpio=signal.gpio;
  },list);
  this.help.textContent=results.length+' assignable routes · page '+(pagination.page+1)+'/'+pagination.pages;
 }else if(stage==='pin-info'){
  const signal=pin.candidate,connector=lookup(pin.connector);
  if(!signal){navigate(this,'pin-board');return;}
  this.title.textContent=signal.gpio+' · '+(signal.selectable?'GPIO details':'Reserved signal');
  this.output.textContent=connector?connector.name:'MCU signal';
  this.body.classList.add('rp-info-screen');
  const metadata=data.pins[signal.gpio];
  const rows=[signal.name,'MCU net '+signal.net,
   signal.kind==='output-control'?'Control GPIO only; output terminals carry switched power.':(connector?.ref||'U2')+(signal.contact?' contact '+signal.contact:'')+' · '+signal.kind.replaceAll('-',' '),
   'Source trace: '+signal.path.join(' → '),
   'MCU '+signal.gpio+' · BGA '+metadata.bga,
   'Source: exact Prime2660 schematic netlist; board revision must match.',
   'Pin YAML is a documentation fixture. Its assignments are unverified for this board.',
   'Fixture label (unverified): '+(metadata.fixture_assignment||'not listed'),
   'Fixture functions (unverified): '+(metadata.fixture_functions.join(', ')||'not listed')];
  // Split long evidence into full readable chunks before paging; never crop a trace.
  const chunks=[],limit=this.size<=320?44:100;
  for(const row of rows){let line='';for(const word of row.split(' ')){if(line.length+word.length+1>limit&&line){chunks.push(line);line='';}line+=(line?' ':'')+word;}if(line)chunks.push(line);}
  const page=pin.info_page||0,pages=Math.ceil(chunks.length/3);
  for(const text of chunks.slice(page*3,page*3+3))this.body.append(element('p','rp-info-line',text));
  button(this,'Details '+(page+1)+'/'+pages,()=>{pin.info_page=(page+1)%pages;this.render();},this.nav);
  if(signal.selectable){button(this,'Use '+serialize(pin.value),()=>commit(this),this.actions,'rp-use');button(this,'Options',()=>navigate(this,'pin-options'),this.nav);}
  button(this,'Back',()=>navigate(this,connector?'pin-connector':'pin-search'),this.actions);
  this.help.textContent=pin.error||(signal.selectable?'Use applies only to this local editor.':'Dedicated peripheral / firmware-reserved; assignment disabled.');
 }else if(stage==='pin-options'){
  this.title.textContent='GPIO modifiers · '+serialize(pin.value);this.body.classList.add('rp-option-list');
  const options=[['!','Invert'],['o','Open drain'],['^','Pull up'],['v','Pull down'],['-','No pull']];
  paged(this,options,([flag,label],parent)=>{
   const enabled=pin.value.flags.includes(flag);
   const item=button(this,flag+' '+label,()=>{
    const next=pin.value.flags.filter(item=>item!==flag&&(!'^v-'.includes(flag)||!'^v-'.includes(item)));
    if(!enabled)next.push(flag);pin.value.flags=['!','o','^','v','-'].filter(item=>next.includes(item));this.render();
   },parent);item.setAttribute('aria-pressed',String(enabled));
  },this.body);
  button(this,'Use '+serialize(pin.value),()=>commit(this),this.actions,'rp-use');
  button(this,'Back',()=>navigate(this,'pin-info'),this.nav);
 }else navigate(this,'pin-board');
};
window.RefinementPins={data,resolve,select,commit,cancel,find,matching,open_region,open_connector};
})();
