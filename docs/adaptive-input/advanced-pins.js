/* Pin editor: local draft only. Source geometry and limits are in advanced-pin-data.js. */
(() => {
'use strict';
const {Demo,element}=window.AdvancedInput;
const flags=['!','o','^','v','-'];
function parse(value){
 const text=String(value??'').trim();if(text==='nc')return {ok:true,nc:true,port:'A',number:0,flags:[]};
 const match=/^[Pp]([A-Ka-k])[._]?(\d{1,2})([!o^v-]*)$/.exec(text);
 if(!match||Number(match[2])>15)return {ok:false,error:'Use PA0–PK15, optional ! o ^ v -, or nc. Port numbers are 0–15.'};
 const options=match[3].split('');if(new Set(options).size!==options.length)return {ok:false,error:'Each modifier can occur once.'};
 if(options.filter(flag=>'^v-'.includes(flag)).length>1)return {ok:false,error:'Choose one pull mode: ^, v or -.'};
 if(options.includes('O'))return {ok:false,error:'Open drain uses lowercase o.'};
 return {ok:true,nc:false,port:match[1].toUpperCase(),number:Number(match[2]),flags:options};
}
function serialize(pin){return pin.nc?'nc':'P'+pin.port+pin.number+flags.filter(flag=>pin.flags.includes(flag)).join('');}
const data=window.AdvancedPinData;
function warning(pin){const name='P'+pin.port+pin.number;return !pin.nc&&data.reserved.includes(name)?name+' is reserved by the source BOARD_PRIME build. Choose another pin.':'';}
Demo.prototype.open_pin=function(value,done,origin=this.state.screen){const parsed=parse(value);this.state.text_return=null;this.state.number_return=null;this.state.pin={value:parsed.ok?parsed:parse('nc'),original:String(value??'nc'),done,origin,region:null,connector:null,error:parsed.ok?'':parsed.error};this.go('pin-board');};
Demo.prototype.pin_editor=function(){
 if(!this.state.pin)this.state.pin={value:parse('nc'),original:'nc',origin:'pin',done:null};
 const p=this.state.pin;const stage=this.state.screen;this.device.classList.add('av-pin-device');this.title.textContent='Pin studio · '+({pin:'Board','pin-board':'Board','pin-region':'Region','pin-connector':'Connector','pin-port':'Port','pin-number':'Number','pin-options':'Options','pin-review':'Review'}[stage]||'Pin');
 this.output.textContent=serialize(p.value);this.help.textContent=p.error||warning(p.value)||'PCB source, not an electrical safety check';
 const route=screen=>{p.error='';this.go(screen);};
 const raw=()=>{if(stage==='pin-port'||stage==='pin-number'||stage==='pin-options'||stage==='pin-review'){this.state.draft=serialize(p.value);this.text('text',value=>{const result=parse(value);if(result.ok)p.value=result;this.go('pin-options');p.error=result.ok?'':result.error;this.render();});}else route('pin-port');};
 this.button('Raw',raw,this.nav,'av-pin-raw');this.button('Board',()=>route('pin-board'),this.nav);this.button('nc',()=>{p.value=parse('nc');route('pin-review');},this.nav);
 const cancel=()=>{const origin=p.origin;this.state.draft=p.original;delete this.state.pin;if(origin==='pin')this.state.pin={value:parse(p.original).ok?parse(p.original):parse('nc'),original:p.original,origin:'pin',done:null};this.state.text_return=null;this.state.number_return=null;this.go(origin==='pin'?'pin':origin);};
 this.button('Cancel',cancel,this.actions);
 if(stage==='pin'||stage==='pin-board'){
  this.body.classList.add('av-pin-map');this.board_map(null);
  const regions=element('div','av-pin-map-regions');this.body.append(regions);
  for(const region of data.regions)this.button(region.name,()=>{p.region=region.id;route('pin-region');},regions,'av-pin-region-button').dataset.region=region.id;
 }else if(stage==='pin-region'){
  this.body.classList.add('av-pin-region');this.board_map(p.region);
  const list=element('div','av-pin-connector-list');this.body.append(list);
  for(const connector of data.connectors.filter(item=>item.region===p.region))this.button(connector.ref+' · '+connector.name,()=>{p.connector=connector.ref;route('pin-connector');},list);
  this.button('Back',()=>route('pin-board'),this.actions);
 }else if(stage==='pin-connector'){
  const connector=data.connectors.find(item=>item.ref===p.connector);this.title.textContent=connector.ref+' · '+connector.name;this.body.classList.add('av-pin-pads');
  for(const pad of connector.pads){const label=pad.number+' · '+(pad.gpio||pad.net||'Unconnected');if(pad.gpio){this.button(label,()=>{p.value=parse(pad.gpio);route('pin-options');});}else{const node=element('div','av-pin-fixed',label);node.title='Source net has no direct MCU GPIO mapping';this.body.append(node);}}
  this.button('Back',()=>route('pin-region'),this.actions);
 }else if(stage==='pin-port'){
  this.body.classList.add('av-pin-grid');for(const port of 'ABCDEFGHIJK')this.button('P'+port,()=>{p.value={...p.value,nc:false,port};route('pin-number');});
  this.button('Back',()=>route('pin-board'),this.actions);
 }else if(stage==='pin-number'){
  this.body.classList.add('av-pin-grid');for(let number=0;number<16;number++)this.button(String(number),()=>{p.value={...p.value,nc:false,number};route('pin-options');});
  this.button('Back',()=>route('pin-port'),this.actions);
 }else if(stage==='pin-options'){
  this.body.classList.add('av-pin-options');
  for(const [flag,label]of [['!','Invert'],['o','Open drain'],['^','Pull up'],['v','Pull down'],['-','No pull']]){
   const active=p.value.flags.includes(flag);const button=this.button(flag+' '+label,()=>{p.value.nc=false;const next=p.value.flags.filter(item=>item!==flag&&(!'^v-'.includes(flag)||!'^v-'.includes(item)));if(!active)next.push(flag);p.value.flags=next;this.render();});button.setAttribute('aria-pressed',String(active));
  }
  this.button('Review',()=>route('pin-review'),this.actions);this.button('Back',()=>route('pin-number'),this.actions);
 }else if(stage==='pin-review'){
  this.body.classList.add('av-pin-review');this.body.append(element('strong','',serialize(p.value)),element('p','',p.value.nc?'Disconnected: no pin is assigned.':'Draft only. Check board revision, voltage, peripheral function and existing allocations before use.'));
  this.button('Done',()=>{const blocked=warning(p.value);if(blocked){p.error=blocked;this.render();return;}const value=serialize(p.value);const done=p.done;delete this.state.pin;this.state.draft=value;if(done)done(value);else{this.state.pin={value:parse(value),original:value,origin:'pin',done:null};this.go('pin-board');this.state.notice='Pin accepted locally: '+value;this.render();}},this.actions);
  this.button('Edit',()=>route('pin-options'),this.actions);
 }
};
Demo.prototype.board_map=function(region){
 const svg=document.createElementNS('http://www.w3.org/2000/svg','svg');svg.setAttribute('class','av-pin-board-svg');svg.setAttribute('role','img');svg.setAttribute('aria-label','Smoothieboard V2 Prime: source connector positions, simplified board geometry');
 const area=region?data.regions.find(item=>item.id===region).bounds:data.bounds;svg.setAttribute('viewBox',area.join(' '));
 const node=(tag,attrs,text)=>{const child=document.createElementNS(svg.namespaceURI,tag);for(const [key,value]of Object.entries(attrs))child.setAttribute(key,String(value));if(text)child.textContent=text;svg.append(child);return child;};
 node('rect',{x:data.bounds[0],y:data.bounds[1],width:data.bounds[2],height:data.bounds[3],rx:2,fill:'#173c3b',stroke:'#9abfb0','stroke-width':.6});
 for(const connector of data.connectors){if(region&&connector.region!==region)continue;for(const pad of connector.pads){const angle=connector.angle*Math.PI/180;const x=connector.x+pad.x*Math.cos(angle)+pad.y*Math.sin(angle),y=connector.y-pad.x*Math.sin(angle)+pad.y*Math.cos(angle);node('circle',{cx:x,cy:y,r:.45,fill:pad.gpio?'#abd8b9':'#879191'});}node('rect',{x:connector.x-2,y:connector.y-2,width:4,height:4,fill:'#d7c18d',stroke:'#293329','stroke-width':.25});node('text',{x:connector.x+2.5,y:connector.y+1,fill:'#edf8ee','font-size':region?2.4:2.8},connector.ref);}
 for(const part of data.landmarks||[])node('rect',{x:part.x-3,y:part.y-3,width:6,height:6,fill:'#20323c',stroke:'#83a8aa','stroke-width':.3});
 if(!region)for(const zone of data.regions){const overlay=node('rect',{x:zone.bounds[0],y:zone.bounds[1],width:zone.bounds[2],height:zone.bounds[3],fill:'transparent',stroke:'#8caf9c','stroke-width':.25,'stroke-dasharray':'1 2'});overlay.addEventListener('click',()=>{if(this.method==='touch'){this.state.pin.region=zone.id;this.go('pin-region');}});}
 this.body.append(svg);
};
window.AdvancedPins={parse,serialize,warning,data};
})();
