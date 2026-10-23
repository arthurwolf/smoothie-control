/* Documentation-only state machine. No machine transport or persistent writes. */
'use strict';
const command_catalog = {...source_catalog.gcodes.gcodes, ...source_catalog.gcodes.mcodes};
const setting_catalog = source_catalog.config.modules.flatMap(module => module.settings);
const escape_html = value => String(value ?? '').replace(/[&<>"']/g, char => ({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[char]));
const size_catalog = {'240': [240,240], '320':[320,240], '480':[480,320], '800':[800,480]};
const descriptions = {
 gcode: ['Guided G-code', 'Build G1 X10 F600. Try M104 next: its parameters should change. Other opens unrestricted text without losing your line.'],
 number: ['Numbers with a head start', 'Choose an acceleration preset, or enter 125.5. Presets are starting points, never automatic application.'],
 text: ['Text without a keyboard', 'Name a job. Reuse a prepared name or compose your own. With two buttons, choose a letter group, then a character.'],
 setting: ['Meaning instead of spelling', 'Choose a documented kinematics solution. Labels explain each choice; numeric and boolean settings use different editors.'],
 jog: ['Jogging, one deliberate step', 'Choose axis, signed distance and speed. Review a simulated relative move. Nothing is sent to a machine.'],
 config: ['A setting chooses its editor', 'Browse acceleration, a boolean and kinematics. The YAML type decides between numeric input, true/false and an enumerated choice.']
};
class InputDemo {
 constructor(root, kind) {
  this.root=root;this.kind=kind;this.size='480';this.method='touch';this.selected=0;this.page=0;this.actions=0;
  this.state=this.initial();this.undo_stack=[];this.last_result='Nothing applied. All values are simulated.';
  root.innerHTML=`<div class="lab-controls"><label>Screen <select class="size"><option value="240">240 × 240</option><option value="320">320 × 240</option><option value="480" selected>480 × 320</option><option value="800">800 × 480</option></select></label><label>Controls <select class="method"><option value="touch">Touch</option><option value="two">Two buttons</option><option value="arrows">Arrow pad + select</option><option value="encoder">Encoder + push</option></select></label><button class="reset">Reset this demo</button></div><div class="workbench"><div class="device-wrap"><div class="screen" tabindex="0" role="group" aria-label="${descriptions[kind][0]} simulated screen"></div></div><aside><p class="adaptation"></p><div class="hardware"></div><p class="hint"></p><label class="host-entry" hidden>Browser keyboard / paste (touch preview only)<input class="host-text" type="text" autocomplete="off"></label><p class="result" role="status"></p><details><summary>Input state & decision</summary><pre class="state"></pre></details></aside></div>`;
  root.querySelector('.size').onchange=e=>{this.size=e.target.value;this.selected=0;this.page=0;this.render();};
  root.querySelector('.method').onchange=e=>{this.method=e.target.value;if(this.state.stage==='number')this.state.dial=this.method==='encoder';this.selected=0;this.page=0;this.render();};
  root.querySelector('.host-text').oninput=e=>{this.state.draft=e.target.value;this.state.error='';this.render();};
  root.querySelector('.reset').onclick=()=>{this.state=this.initial();this.undo_stack=[];this.selected=0;this.page=0;this.last_result='Reset to the simulated starting value.';this.render();};
  root.querySelector('.screen').onkeydown=e=>this.key(e);
  this.render();
 }
 initial(){return {stage:this.kind==='gcode'?'family':this.kind==='jog'?'axis':this.kind==='config'?'settings':'presets',draft:'',family:'',command:'',params:{},field:'',setting:this.kind==='setting'?'arm_solution':'acceleration',axis:'X',distance:'1',speed:'300',mode:'',group:'',shift:false,raw:false,dial:true,step:1,error:''};}
 add(label, run, help=''){this.options.push({label,run,help});}
 transition(run){this.undo_stack.push(structuredClone(this.state));run();this.selected=0;this.page=0;this.render();}
 numeric_spec(){
  const s=this.state;
  if(s.mode==='parameter') return {label:s.field,unit:this.parameter()?.unit??'',integer:this.parameter()?.type==='integer',presets:s.field==='F'?['300','600','1200']:['0','1','10'],min:s.field==='F'?0:null,max:null};
  if(s.mode==='speed') return {label:'Jog speed',unit:'mm/min',presets:['60','300','600'],min:0.01,max:1200};
  if(this.kind==='jog')return {label:'Jog distance',unit:'mm',presets:['0.1','1','10'],min:-100,max:100};
  const entry=setting_catalog.find(entry=>entry.name===s.setting);
  return {label:s.setting,unit:entry?.units??'',presets:(entry?.typical_values??[]).slice(0,4).map(p=>String(p.value)),min:0,max:10000};
 }
 parameter(){return command_catalog[this.state.command]?.parameters?.find(p=>p.letter===this.state.field);}
 number_error(){const v=this.state.draft,spec=this.numeric_spec();if(!/^[+-]?(?:\d+(?:\.\d*)?|\.\d+)$/.test(v))return 'Enter a complete number.';const n=Number(v);if(spec.integer&&!Number.isInteger(n))return 'Enter a whole number for this parameter.';if(!Number.isFinite(n))return 'Number is too large.';if(spec.min!==null&&n<spec.min)return `Minimum ${spec.min} ${spec.unit}.`;if(spec.max!==null&&n>spec.max)return `Maximum ${spec.max} ${spec.unit}.`;return '';}
 finish_number(){const s=this.state;const error=this.number_error();if(error){s.error=error;return;}
  s.error='';if(s.mode==='parameter'){s.params[s.field]=s.draft;s.stage='parameters';s.draft='';}
  else if(this.kind==='jog'){if(s.mode==='speed')s.speed=s.draft;else s.distance=s.draft;s.stage='jog-menu';s.mode='';s.draft='';}
  else s.stage='review';
 }
 review_value(){const s=this.state;if(['number','config','setting'].includes(this.kind)){const entry=setting_catalog.find(e=>e.name===s.setting);return `${s.setting}: ${s.draft}${entry?.units?' '+entry.units:''}`;}return s.draft;}
 line(){const s=this.state;return [s.command,...Object.entries(s.params).map(([key,value])=>(/^[A-Z]$/.test(key)?key:'')+value)].filter(Boolean).join(' ');}
 build(){
  this.options=[];const s=this.state;this.title=descriptions[this.kind][0];this.help='';this.value=s.draft;
  if(s.stage==='family'){
   this.help='Choose a command family. G = motion; M = machine functions.';
   for(const family of ['G','M'])this.add(family,()=>{s.family=family;s.draft='';s.stage='command-number';},family==='G'?'Motion, coordinates and positioning':'Machine functions and configuration');
   this.add('Other · free text',()=>{s.draft=this.line();s.stage='raw';s.raw=true;});
  } else if(s.stage==='command-number'){
   this.title=`${s.family} · command number`;this.value=s.family+s.draft;this.help='Numbers narrow documented commands; choose a full command to continue.';
   const commands=Object.keys(command_catalog).filter(code=>code.startsWith(s.family+s.draft)).sort((a,b)=>parseFloat(a.slice(1))-parseFloat(b.slice(1)));
   for(const code of commands.slice(0,s.draft?8:5))this.add(code,()=>{s.command=code;s.params={};s.draft='';s.stage='parameters';},(command_catalog[code].description??[])[0]);
   for(const digit of '0123456789.')if(commands.some(code=>code.slice(s.family.length+s.draft.length).startsWith(digit)))this.add(digit,()=>{s.draft+=digit;});
   if(s.draft)this.add('Delete digit',()=>{s.draft=s.draft.slice(0,-1);});
   this.add('Other · free text',()=>{s.draft=s.family+s.draft;s.stage='raw';s.raw=true;});
  } else if(s.stage==='parameters'){
   this.title=`${s.command} · parameters`;this.value=this.line();this.help=s.error||((command_catalog[s.command]?.description??[])[0]??'No description.');
   for(const param of command_catalog[s.command]?.parameters??[])this.add(`${param.letter}${s.params[param.letter]!==undefined?' · edit':''}`,()=>{s.error='';if(param.type==='flag'){s.params[param.letter]='';return;}s.field=param.letter;s.mode='parameter';s.draft=s.params[param.letter]??'';s.stage=param.type==='string'?'text':'presets';},`${param.description??''} ${param.unit??''}`);
   this.add('Review line',()=>{const missing=(command_catalog[s.command]?.parameters??[]).filter(p=>p.required&&s.params[p.letter]===undefined);if(missing.length){s.error='Required: '+missing.map(p=>p.letter).join(', ');return;}s.error='';s.draft=this.line();s.stage='review';},'Review local draft; no transmission.');
   this.add('Other · free text',()=>{s.draft=this.line();s.stage='raw';s.raw=true;});
   for(const key of Object.keys(s.params))this.add(`Remove ${key}`,()=>{delete s.params[key];});
  } else if(s.stage==='axis'){
   this.help='Select the axis for a simulated relative jog.';
   for(const axis of ['X','Y','Z'])this.add(axis,()=>{s.axis=axis;s.stage='presets';s.mode='distance';});
  } else if(s.stage==='jog-menu'){
   this.value=`${s.axis} ${s.distance} mm @ ${s.speed} mm/min`;this.help='Choose another value or review one discrete simulated movement.';
   this.add('Distance',()=>{s.mode='distance';s.draft=s.distance;s.stage='presets';});
   this.add('Speed',()=>{s.mode='speed';s.draft=s.speed;s.stage='presets';});
   this.add('Change axis',()=>{s.stage='axis';});
   this.add('Review jog',()=>{s.draft=`Relative jog ${s.axis}${s.distance} at ${s.speed} mm/min`;s.stage='review';});
  } else if(s.stage==='settings'){
   this.help='The documented type chooses the editor. Current values below are demo fixtures.';
   for(const name of ['acceleration','arm_solution','network.enable']){const entry=setting_catalog.find(e=>e.name===name);if(entry)this.add(name,()=>{s.setting=name;s.draft='';s.stage='presets';},entry.description);}
  } else if(s.stage==='presets'){
   const entry=setting_catalog.find(e=>e.name===s.setting);
   if((this.kind==='setting'||this.kind==='config')&&s.setting==='arm_solution'){
    this.title='Kinematics';this.help=entry?.description??'Choose a documented arm solution.';
    const values=entry?.valid_values??entry?.typical_values??[];
    for(const item of values){const value=typeof item==='object'?item.value:item;this.add(String(value),()=>{s.draft=String(value);s.stage='review';},item.description??'Documented value');}
    if(!values.length)this.help='No enumerable values in retained data. Choose a different setting.';
   }else if(this.kind==='config'&&['boolean','bool'].includes(entry?.type)){
    this.title=s.setting;this.help=entry.description;
    for(const value of ['true','false'])this.add(value,()=>{s.draft=value;s.stage='review';},value==='true'?'Enable this feature':'Disable this feature');
   } else if(this.kind==='text'){
    this.title='Job name';this.help='Prepared names save typing. Custom input is always available.';
    for(const value of ['Front panel','Calibration cube','Bracket left'])this.add(value,()=>{s.draft=value;s.stage='review';});
    this.add('Custom text',()=>{s.stage='text';});
   }else{
    const spec=this.numeric_spec();this.title=spec.label;this.value=s.draft?`${s.draft} ${spec.unit}`:'Choose a preset or enter a value';this.help='Use a prepared value immediately in the draft, or enter a custom value. Nothing is applied yet.';
    for(const value of spec.presets)this.add(`${value} ${spec.unit}`,()=>{s.draft=value;this.finish_number();},'Prepared value; review before confirming.');
    this.add('Enter a value',()=>{s.stage='number';s.dial=true;});
   }
  } else if(s.stage==='number'){
   const spec=this.numeric_spec();this.title=spec.label;this.value=(s.draft||'…')+' '+spec.unit;this.help=s.error||'Enter digits, a decimal or sign; Done validates the complete value.';
   if(this.method==='encoder'){
    this.help=s.error||(s.dial?`Turn to change by ${s.step} ${spec.unit}; push opens actions. No value is applied.`:'Turn to browse actions; push selects. Done validates the draft; resolution resumes adjustment.');
    this.add('Turn to adjust · push for actions',()=>{s.dial=!s.dial;});
    for(const step of (spec.integer?[1,10,100]:[0.1,1,10]))this.add(`Resolution ${step}`,()=>{s.step=step;s.dial=true;});
   }
   this.add('Done',()=>this.finish_number());
   for(const digit of '1234567890')this.add(digit,()=>{s.draft+=digit;s.error='';});
   if(!spec.integer&&!s.draft.includes('.'))this.add('.',()=>{s.draft+='.';s.error='';});
   if(spec.min===null||spec.min<0)this.add('±',()=>{s.draft=s.draft.startsWith('-')?s.draft.slice(1):'-'+s.draft;});
   this.add('Delete',()=>{s.draft=s.draft.slice(0,-1);s.error='';});
   for(const step of (spec.integer?[1,10]:[0.1,1,10])){this.add(`+${step}`,()=>{s.draft=String(Math.round(((Number(s.draft)||0)+step)*1e6)/1e6);s.error='';});this.add(`−${step}`,()=>{s.draft=String(Math.round(((Number(s.draft)||0)-step)*1e6)/1e6);s.error='';});}
  } else if(s.stage==='text'||s.stage==='raw'){
   this.title=s.stage==='raw'?'Free text · not validated':s.mode==='parameter'?`${s.command} · ${s.field} text`:'Job name';this.help=s.stage==='raw'?'Unrestricted draft. No claim of valid syntax or machine compatibility.':'Choose a prepared fragment or characters. Case and punctuation stay explicit.';this.value=s.draft||'…';
   const alphabet=s.shift?'ABCDEFGHIJKLMNOPQRSTUVWXYZ':'abcdefghijklmnopqrstuvwxyz';const symbols=' ._-+/;=()[],:*#?!@%&<>\"\'\\{}|~^$`';
   if(this.method!=='touch'&&!s.group){
    for(const group of [alphabet.slice(0,6),alphabet.slice(6,12),alphabet.slice(12,18),alphabet.slice(18), '0123456789', symbols.slice(0,10),symbols.slice(10,20),symbols.slice(20)])this.add(group,()=>{s.group=group;},'Open a small character group');
   } else {
    for(const char of s.group||alphabet+'0123456789'+symbols)this.add(char===' '?'Space':char,()=>{s.draft+=char;s.group='';});
    if(s.group)this.add('Other group',()=>{s.group='';});
   }
   this.add(s.shift?'Lowercase':'Uppercase',()=>{s.shift=!s.shift;s.group='';});
   this.add('Delete',()=>{s.draft=s.draft.slice(0,-1);});
   this.add(s.mode==='parameter'&&!s.raw?'Use parameter text':'Review text',()=>{if(!s.draft.trim()){s.error='Enter some text first.';return;}s.error='';if(s.mode==='parameter'&&!s.raw){s.params[s.field]=s.draft;s.draft='';s.stage='parameters';}else s.stage='review';});
   if(s.error)this.help=s.error;
  } else if(s.stage==='review'){
   this.title='Review · simulation';this.value=this.review_value();this.help=this.kind==='gcode'?`${s.raw?'Unvalidated free text. ':''}Syntax guidance is not machine safety validation. This draft will only be recorded on this page.`:'Confirm this local example, or undo to edit. Reloading clears all examples.';
   this.add('Confirm locally',()=>{this.last_result=`Confirmed locally: ${this.review_value()}. No machine command or configuration write occurred.`;s.stage='complete';});
  } else if(s.stage==='complete'){
   this.title='Recorded in demo';this.value=s.draft;this.help='No machine connected. Start again to explore another path.';
   this.add('Start again',()=>{this.state=this.initial();this.undo_stack=[];});
  }
  if(this.undo_stack.length)this.add('Back · undo',()=>{const previous=this.undo_stack.pop();this.state=previous??this.initial();this.selected=0;this.page=0;this.render();},'Restore the previous input state.');
  this.add('Cancel input',()=>{this.state=this.initial();this.undo_stack=[];this.last_result='Input cancelled. Nothing applied.';},'Discard this draft; never apply it.');
 }
 activate(index){const option=this.options[index];if(!option)return;this.actions++;if(option.label==='Back · undo'){option.run();return;}this.transition(option.run);}
 move(delta){if(this.method==='encoder'&&this.state.stage==='number'&&this.state.dial){this.state.draft=String(Math.round(((Number(this.state.draft)||0)+delta*this.state.step)*1e6)/1e6);this.state.error='';this.render();return;}this.selected=(this.selected+delta+this.options.length)%this.options.length;this.render();}
 select(){if(this.method==='encoder'&&this.state.stage==='number'&&this.state.dial){this.state.dial=false;this.selected=this.options.findIndex(o=>o.label==='Done');this.render();}else this.activate(this.selected);}
 key(event){if(event.key==='Tab')return;const key=event.key;if(['ArrowDown','ArrowRight','ArrowUp','ArrowLeft','Enter',' ','Escape'].includes(key)){event.preventDefault();if(key==='Enter'||key===' ')this.select();else if(key==='Escape'){const idx=this.options.findIndex(o=>o.label==='Back · undo');if(idx>=0)this.activate(idx);}else this.move(key==='ArrowDown'||key==='ArrowRight'?1:-1);}}
 render(){
  this.build();this.selected=Math.min(this.selected,this.options.length-1);const [width,height]=size_catalog[this.size],touch=this.method==='touch';
  const screen=this.root.querySelector('.screen');screen.style.width=width+'px';screen.style.height=height+'px';screen.className=`screen ${touch?'touch':'physical'} ${width<=320?'compact':''}`;
  const per_page=width<=320?4:width<800?8:15;const pages=Math.ceil(this.options.length/per_page);this.page=Math.min(this.page,pages-1);
  const items=touch?this.options.slice(this.page*per_page,(this.page+1)*per_page):[this.options[this.selected]];
  screen.innerHTML=`<header>${escape_html(this.title)}</header><output>${escape_html(this.value||'Choose to begin')}</output><div class="choices">${items.map((option,index)=>`<button data-index="${touch?this.page*per_page+index:this.selected}" ${touch?'':'tabindex="-1"'} title="${escape_html(option.help)}">${escape_html(option.label)}</button>`).join('')}</div><footer>${escape_html(touch?this.help:(this.state.stage==='number'&&this.method==='encoder'?this.help:(this.options[this.selected]?.help||this.help)))}</footer><div class="pagination">${touch?`<button class="prev" ${this.page===0?'disabled':''}>Previous</button><span>${this.page+1} / ${pages}</span><button class="next" ${this.page===pages-1?'disabled':''}>Next</button>`:`Choice ${this.selected+1} of ${this.options.length}`}</div>`;
  for(const button of screen.querySelectorAll('[data-index]'))button.onclick=()=>{if(touch)this.activate(Number(button.dataset.index));};
  if(touch){screen.querySelector('.prev').onclick=()=>{this.page--;this.render();};screen.querySelector('.next').onclick=()=>{this.page++;this.render();};}
  const hardware=this.root.querySelector('.hardware');hardware.innerHTML=touch?'':this.method==='two'?'<button data-action="next">Next</button><button data-action="select">Select</button>':this.method==='encoder'?'<button data-action="previous">Turn left</button><button data-action="select">Push</button><button data-action="next">Turn right</button>':'<button data-action="previous">↑ Previous</button><button data-action="next">↓ Next</button><button data-action="back">← Back</button><button data-action="select">Select →</button>';
  for(const button of hardware.querySelectorAll('button'))button.onclick=()=>{if(button.dataset.action==='select')this.select();else if(button.dataset.action==='back'){const idx=this.options.findIndex(o=>o.label==='Back · undo');if(idx>=0)this.activate(idx);}else this.move(button.dataset.action==='previous'?-1:1);};
  this.root.querySelector('.adaptation').textContent=`${width} × ${height}: ${touch?per_page+' choices per page; direct touch targets.':'one focused choice with its meaning; screen touch is disabled.'} Draft retained when you change size or controls.`;
  this.root.querySelector('.hint').textContent=touch?'Touch the simulated screen. Previous/Next pages expose all actions.':this.method==='two'?'Exactly two buttons: Next cycles every choice, Select activates it. Back and Cancel are choices too. Keyboard: Right and Enter.':this.method==='encoder'&&this.state.stage==='number'?'Turn adjusts the number at the selected resolution; push opens Done, resolution and editing actions. No confirmation occurs while turning.':'Use the physical controls below. Keyboard arrows browse; Enter selects; Escape goes back. Click the screen frame to focus keyboard controls.';
  const host=this.root.querySelector('.host-entry');host.hidden=!(touch&&['text','raw'].includes(this.state.stage));const host_input=this.root.querySelector('.host-text');if(host_input.value!==this.state.draft)host_input.value=this.state.draft;
  this.root.querySelector('.result').textContent=this.last_result;
  this.root.querySelector('.state').textContent=JSON.stringify({stage:this.state.stage,command:this.state.command,parameters:this.state.params,draft:this.state.draft,setting:this.state.setting,control_actions:this.actions},null,2);
 }
}
window.adaptive_demos=[...document.querySelectorAll('[data-demo]')].map(root=>new InputDemo(root,root.dataset.demo));
