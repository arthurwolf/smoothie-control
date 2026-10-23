/* Documentation prototype. All drafts remain in this page; no machine I/O. */
(() => {
'use strict';
const common = 'etaoinshrdlucmfwygpb';
const groups = {Common: common, Rare: 'vkjxqz', Numbers: '0123456789', Symbols: '!"#$%&\'()*+,-./:;<=>?@[\\]^_`{|}~'};
const styles = [
 ['None of these', null], ['Digits', '0123456789'], ['Hex lowercase', '0123456789abcdef'], ['Hex uppercase', '0123456789ABCDEF'],
 ['Lowercase Latin', 'abcdefghijklmnopqrstuvwxyz'], ['Uppercase Latin', 'ABCDEFGHIJKLMNOPQRSTUVWXYZ'], ['Mixed Latin', 'abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ'],
 ['Words with spaces', 'abcdefghijklmnopqrstuvwxyz '], ['Words with dashes', 'abcdefghijklmnopqrstuvwxyz-'], ['Words with underscores', 'abcdefghijklmnopqrstuvwxyz_'],
 ['Words and digits', 'abcdefghijklmnopqrstuvwxyz0123456789'], ['Camel case words', 'abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ'],
 ['Mixed with symbols', null], ['Base64 characters', 'ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/=']
];
const number_valid = value => /^[-+]?(?:\d+(?:\.\d*)?|\.\d+)$/.test(value) && Number.isFinite(Number(value));
const wifi_valid = value => /^[\x20-\x7e]{8,63}$/.test(value) || /^[0-9a-fA-F]{64}$/.test(value);
const element = (tag, class_name, value) => { const node = document.createElement(tag); node.className = class_name || ''; if (value !== undefined) node.textContent = value; return node; };
const instance_names = () => [...new Set((typeof revision_settings!=='undefined'?revision_settings:[]).filter(item=>item.section==='switch'&&item.name.includes('.')).map(item=>item.name.split('.')[0]))];
const literal_default = value => typeof value==='boolean'||typeof value==='number'||/^(?:true|false|nc|[-+]?\d+(?:\.\d+)?)$/.test(String(value??'')) ? value : '';
const clean_choice = value => {const text=String(value);return /^(["']).*\1$/.test(text)?text.slice(1,-1):value;};
const initial_state = kind => ({screen: kind === 'wifi' ? 'styles' : kind, draft:'',group:'Common',bank:0,upper:false,focus:0,notice:'',style:null,show:false,config:{},instances:instance_names(),axes:{},command:'G1',two_bank:false});
const catalogue = typeof source_catalog !== 'undefined' ? source_catalog.gcodes : {};
class Demo {
 constructor(root) {
  this.root = root; this.kind = root.dataset.kind; this.device = root.querySelector('.rv-device'); this.hardware = root.querySelector('.rv-hardware');
  this.state = initial_state(this.kind);
  this.size = Number(root.querySelector('.rv-size')?.value || 480); this.method = root.querySelector('.rv-method')?.value || 'touch';
  root.querySelector('.rv-size')?.addEventListener('change', event => { this.size = Number(event.target.value); this.render(); });
  root.querySelector('.rv-method')?.addEventListener('change', event => { this.method = event.target.value; this.state.focus = 0; this.render(); });
  for (const name of ['fill', 'balance']) root.querySelector('.rv-' + name)?.addEventListener('change', () => this.render());
  root.querySelector('.rv-reset')?.addEventListener('click', () => { this.state=initial_state(this.kind);this.render(); });
  this.device.addEventListener('keydown', event => { if (['ArrowRight','ArrowDown','ArrowLeft','ArrowUp','Enter',' '].includes(event.key)) { event.preventDefault(); if (event.key === 'Enter' || event.key === ' ') this.activate(); else this.move(event.key); } });
  this.render();
 }
 button(label, action, parent = this.body, class_name = '') {
  const button = element('button', 'rv-key ' + class_name); button.type = 'button'; button.append(element('span', 'rv-label', label));
  button.dataset.action = label; button._rv_action = action; button.addEventListener('click', () => { if (this.method === 'touch') action(); }); parent.append(button);button._rv_region=parent===this.nav?'nav':parent===this.actions?'actions':'body'; this.buttons.push(button); return button;
 }
 go(screen) { if(screen==='review'&&this.state.screen!=='review') this.state.review_origin=this.state.screen; this.state.screen = screen; this.state.focus = 0; this.state.notice = ''; this.render(); }
 append(value) { this.state.draft += value; this.render(); }
 text(screen = 'text', callback = null) { this.state.review_text = ''; this.state.text_return = callback; this.go(screen); }
 numeric(value, callback, title) { this.state.review_text = ''; this.state.draft = number_valid(String(value ?? '')) ? String(value) : '';  this.state.number_return = callback; this.state.editor_title = title; this.go('presets'); }
 cancel() { this.state.draft='';this.state.review_text='';this.state.show=false;this.state.editor_description='';this.state.number_return=null;this.state.text_return=null;this.state.two_bank=false;this.go(this.kind==='wifi'?'styles':this.kind); }
 render() {
  const s = this.state; this.buttons = []; this.device.replaceChildren(); this.device.style.width = this.size + 'px'; this.device.style.height = ({240:240,320:240,480:320,800:480})[this.size] + 'px';
  this.device.dataset.size = String(this.size); this.device.dataset.method = this.method; this.device.dataset.fill = String(this.root.querySelector('.rv-fill')?.checked !== false); this.device.dataset.balance = String(this.root.querySelector('.rv-balance')?.checked !== false);
  this.device.classList.toggle('rv-compact', this.size <= 320);
  this.title = element('div','rv-title', this.kind === 'wifi' ? 'Wi-Fi · local draft' : 'Adaptive ' + this.kind + ' input'); this.output = element('div','rv-output'); this.nav = element('div','rv-nav'); this.body = element('div','rv-body'); this.actions = element('div','rv-actions'); this.help = element('div','rv-help', s.notice || s.editor_description || 'Prototype only · nothing sent'); this.device.append(this.title,this.output,this.nav,this.body,this.actions,this.help);
  this.output.textContent = this.kind === 'wifi' && !s.show ? '•'.repeat(Math.min(s.draft.length, 28)) + (s.draft.length ? ' (' + s.draft.length + ')' : 'Enter password') : s.draft || 'Choose an option';
  const screen = s.screen;
  if (screen === 'typography') this.typography();
  else if (screen === 'text' || screen === 'wifi') this.keyboard();
  else if (screen === 'styles') this.style_menu();
  else if (screen === 'number' || screen === 'presets') this.presets();
  else if (screen === 'keypad') this.keypad();
  else if (screen === 'review') this.review();
  else if (screen === 'gcode' || screen.startsWith('gcode-')) this.gcode();
  else if (screen === 'config' || screen.startsWith('config-')) this.config();
  if(this.method==='two'&&(screen==='text'||screen==='wifi')) {
   const back=this.button(s.two_bank?'Back to groups':'Enter key bank',()=>{s.two_bank=!s.two_bank;s.focus=0;this.render();},this.nav);back._rv_region='hierarchy';
   this.buttons=s.two_bank?this.buttons.filter(button=>button._rv_region==='body'||button===back):[back,...this.buttons.filter(button=>button!==back&&button._rv_region!=='body')];
  }
  s.focus = Math.max(0, Math.min(s.focus, this.buttons.length - 1)); this.highlight(); this.render_hardware();
  const status = this.root.querySelector('.rv-status'); if (status) status.textContent = this.size + ' px · ' + this.method + ' · ' + (s.notice || 'Local preview');
  this.root.dispatchEvent(new CustomEvent('rv-render', {bubbles:true}));
 }
 keyboard() {
  const s = this.state; const limited = this.kind === 'wifi' && s.style !== null;
  const alphabet = limited ? s.style : groups[s.group];
  if (!limited) {
   for (const name of Object.keys(groups)) this.button(name, () => { s.group = name; s.bank = 0;s.two_bank=true;s.focus=0; this.render(); }, this.nav, s.group === name ? 'is-active' : '');
  } else { this.button('All characters', () => { s.style = null; s.group = 'Common'; s.bank = 0; this.render(); }, this.nav); this.button(styles[s.style_index]?.[0] || 'Style', () => this.go('styles'), this.nav); }
  let chars = alphabet;
  if (this.size >= 640 && !limited && (s.group === 'Common' || s.group === 'Rare')) { chars = 'qwertyuiopasdfghjklzxcvbnm'; this.body.classList.add('rv-qwerty'); }
  else if (this.size <= 320 || (limited && chars.length > 20)) {
   const banks = Math.ceil(chars.length / 8);
   for (let i = 0; i < banks; i++) { const title = chars.slice(i*8, i*8+8); this.button(title, () => { s.bank = i;s.two_bank=true;s.focus=0; this.render(); }, this.nav, s.bank === i ? 'is-active' : ''); }
   chars = chars.slice(s.bank * 8, s.bank * 8 + 8);
  }
  this.body.classList.add('rv-characters');
  if (this.size === 480 && !limited && s.group === 'Common') this.body.classList.add('rv-weighted');
  let common_box = this.body, rest_box = this.body;
  if (this.body.classList.contains('rv-weighted')) { common_box = element('div','rv-common'); rest_box = element('div','rv-rest'); this.body.append(common_box,rest_box); }
  else { this.body.classList.add('rv-grid'); this.body.style.gridTemplateColumns = this.size >= 640 ? 'repeat(10,minmax(0,1fr))' : 'repeat(4,minmax(0,1fr))'; }
  if (this.size >= 640 && !limited && (s.group === 'Common' || s.group === 'Rare')) {
   this.body.classList.remove('rv-grid');this.body.classList.add('rv-keyboard');
   for (const row of ['qwertyuiop','asdfghjkl','zxcvbnm']) { const row_box=element('div','rv-keyrow'); this.body.append(row_box); for(const char of row) this.button(s.upper?char.toUpperCase():char,()=>this.append(s.upper?char.toUpperCase():char),row_box); }
  } else for (const char of chars) this.button(char === ' ' ? 'Space' : s.upper ? char.toUpperCase() : char, () => this.append(s.upper ? char.toUpperCase() : char), common.slice(0,4).includes(char)?common_box:rest_box, common.slice(0,4).includes(char) ? 'rv-common-key' : '');
  this.button('Case', () => { s.upper = !s.upper; this.render(); }, this.nav); this.button('Space', () => this.append(' '), this.actions);
  this.button('Delete', () => { s.draft = s.draft.slice(0,-1); this.render(); }, this.actions);
  this.button('Review', () => this.go('review'), this.actions); this.button('Cancel', () => this.cancel(), this.actions);
  if (this.kind === 'wifi') this.button(s.show ? 'Hide' : 'Show', () => { s.show = !s.show; this.render(); }, this.nav);
 }
 style_menu() { this.title.textContent = 'Password style'; this.body.classList.add('rv-list'); for (let i=0;i<styles.length;i++) this.button(styles[i][0], () => { this.state.style = styles[i][1]; this.state.style_index = i; this.state.bank=0; this.go('wifi'); }); this.button('Cancel', () => { this.state.draft='';this.state.review_text='';this.state.show=false;this.state.text_return=null;this.state.number_return=null; this.state.notice='Cancelled locally'; this.render(); }, this.actions); }
 presets() {
  this.title.textContent = this.state.editor_title || 'Number · choose preset'; this.body.classList.add('rv-presets','rv-grid');
  for (const value of [1,5,10,100]) this.button(String(value), () => { this.state.draft=String(value); this.go('review'); });
  this.button('Custom', () => this.go('keypad')); this.button('Cancel', () => this.cancel());
 }
 keypad() {
  this.title.textContent = this.state.editor_title || 'Number pad'; this.body.classList.add('rv-keypad','rv-grid');
  for (const value of ['7','8','9','4','5','6','1','2','3','±','0','.']) this.button(value, () => { if (value === '±') this.state.draft=this.state.draft.startsWith('-')?this.state.draft.slice(1):'-'+this.state.draft; else this.state.draft += value; this.render(); });
  this.button('Delete', () => { this.state.draft=this.state.draft.slice(0,-1); this.render(); }, this.actions); this.button('Review', () => { if(number_valid(this.state.draft)) this.go('review'); else {this.state.notice='Enter a finite number'; this.render();} }, this.actions); this.button('Cancel', () => this.cancel(), this.actions);
 }
 review() {
  const s=this.state; this.title.textContent='Review · local only'; this.body.classList.add('rv-review');
  const content = element('pre','rv-review-text', this.kind==='wifi' && !s.show ? 'Password hidden · '+s.draft.length+' characters' : s.review_text || s.draft || '(empty)'); this.body.append(content);
  this.button('Done', () => {
   if(this.kind==='wifi' && !wifi_valid(s.draft)){s.notice='WPA2: 8–63 ASCII or 64 hex';this.render();return;}
   if(s.number_return){if(!number_valid(s.draft)){s.notice='Enter a finite number';this.render();return;}const callback=s.number_return;s.number_return=null;callback(Number(s.draft));return;}
   if(s.text_return){const callback=s.text_return;s.text_return=null;callback(s.draft);return;}
   s.notice='Accepted locally · not sent or saved';this.render();
  },this.actions);
  this.button('Edit', () => {s.review_text='';this.go(s.review_origin || (this.kind==='wifi'?'wifi':this.kind==='number'?'keypad':this.kind==='gcode'?'gcode':this.kind==='config'?'config':'text'));},this.actions);
  this.button('Cancel',()=>this.cancel(),this.actions);
 }
 typography(){this.output.textContent='Optional fill + balanced wrapping';this.body.classList.add('rv-typography','rv-grid');this.body.style.gridTemplateColumns='repeat(2,minmax(0,1fr))';for(const label of ['Cancel input','Review text','Start near answer','An unusually long descriptive action label'])this.button(label,()=>{this.state.notice='Selected '+label;this.render();});}
 gcode(){
  const s=this.state;this.body.classList.add('rv-list');
  if(s.screen==='gcode') {this.output.textContent='Build command · never execute';for(const family of ['G','M'])this.button(family+' commands',()=>{s.family=family;this.go('gcode-list');});this.button('Raw command',()=>{s.draft='';this.text('text',value=>{s.review_text=value;this.go('review');});});}
  else if(s.screen==='gcode-list'){
   const records=catalogue[s.family==='G'?'gcodes':'mcodes']||{};const names=Object.keys(records).filter(name=>name.startsWith(s.family)).sort((a,b)=>parseFloat(a.slice(1))-parseFloat(b.slice(1)));
   for(const name of names.length?names:['G0','G1'])this.button(name,()=>{s.command=name;s.axes={};if(name==='G0'||name==='G1')this.go('gcode-mode');else{s.parameters=records[name]?.parameters||[];this.go('gcode-parameters');}});
  }else if(s.screen==='gcode-mode'){this.output.textContent=s.command+' · explicit coordinate mode';for(const mode of ['Absolute G90','Relative G91'])this.button(mode,()=>{s.mode=mode.endsWith('90')?'G90':'G91';this.go('gcode-axis');});}
  else if(s.screen==='gcode-axis'){this.output.textContent=s.mode+' '+s.command+' '+Object.entries(s.axes).map(([key,value])=>key+value).join(' ');for(const axis of ['X','Y','Z'])this.button(axis,()=>this.numeric(s.axes[axis]??'',value=>{s.axes[axis]=value;this.go('gcode-axis');},axis+(s.mode==='G91'?' distance':' coordinate')+' (mm)'));this.button(s.command==='G1'?'Feed rate':'Review rapid move',()=>{if(!Object.keys(s.axes).length){s.notice='Choose at least one axis';this.render();return;}if(s.command==='G1')this.numeric(s.feed??'',value=>{if(value<=0){this.go('gcode-axis');s.notice='Feed rate must be positive';this.render();return;}s.feed=value;this.gcode_review();},'Feed (mm/min)');else this.gcode_review();});}
  else if(s.screen==='gcode-parameters'){
   this.output.textContent=s.command+' · source parameters';
   for(const parameter of s.parameters)this.button(parameter.letter+' · '+parameter.type,()=>{
    s.editor_description=Array.isArray(parameter.description)?parameter.description.join(' '):String(parameter.description||'');const type=String(parameter.type||'').toLowerCase();
    if(/flag|boolean/.test(type)){s.axes[parameter.letter]='';this.render();return;}
    const done=value=>{if(type==='integer'&&!Number.isInteger(value)){this.go('gcode-parameters');s.notice='Integer required; value unchanged';this.render();return;}s.axes[parameter.letter]=value;this.go('gcode-parameters');};
    if(/coordinate|offset|distance|speed|percentage|number|integer|decimal|float|temperature|time|angle|index|count/.test(type))this.numeric(s.axes[parameter.letter]??'',done,parameter.letter+(parameter.unit?' ('+parameter.unit+')':''));
    else {s.draft=String(s.axes[parameter.letter]??'');this.text('text',done);}
   });
   this.button('Review',()=>{const missing=s.parameters.filter(parameter=>parameter.required===true&&!(parameter.letter in s.axes));if(missing.length){s.notice='Required: '+missing.map(parameter=>parameter.letter).join(', ');this.render();return;}s.review_text=s.command+' '+Object.entries(s.axes).map(([key,value])=>key+value).join(' ');this.go('review');});
  }
  this.button('Back',()=>this.go('gcode'),this.actions);
 }
 gcode_review(){const s=this.state;s.review_text='G21\n'+s.mode+'\n'+s.command+' '+Object.entries(s.axes).map(([key,value])=>key+value).join(' ')+(s.command==='G1'?' F'+s.feed:'');s.draft=s.review_text;this.go('review');}
 settings(){const raw=typeof revision_settings!=='undefined'?revision_settings:[];return Array.isArray(raw)?raw:raw.entries||[];}
 config(){
  const s=this.state;const records=this.settings();this.body.classList.add('rv-list');
  if(s.screen==='config'){
   this.output.textContent='Staged configuration · no machine writes';const sections=[...new Set(records.map(item=>item.section||item.module||'Other'))];
   for(const section of sections)this.button(section,()=>{s.section=section;this.go('config-section');});
   this.button('Switch instances',()=>this.go('config-switches'));this.button('Review INI',()=>{s.review_text=this.ini();this.go('review');});
  }else if(s.screen==='config-enum'){
   const item=s.enum_item;this.title.textContent=item.name;this.output.textContent='Choose a documented value';
   for(const choice of item.valid_values){const value=clean_choice(typeof choice==='object'?choice.value:choice);this.button(String(value),()=>{s.config[(item.section||item.module||'Other')+'.'+item.name]=value;this.go(s.enum_origin);});}
  }else if(s.screen==='config-section'){
   this.title.textContent=s.section;
   for(const item of records.filter(item=>(item.section||item.module||'Other')===s.section))this.button(item.name+': '+String(s.config[(item.section||item.module||'Other')+'.'+item.name]??item.default??''),()=>this.edit_setting(item));
  }else if(s.screen==='config-switches'){
   this.output.textContent='[switch] · named local instances';for(const name of s.instances)this.button(name,()=>{s.instance=name;this.go('config-instance');});
   this.button('Add switch',()=>{s.draft='';this.text('text',value=>{if(!/^[a-z][a-z0-9_]*$/.test(value)||s.instances.includes(value)){this.go('config-switches');s.notice='Unique lowercase name required';this.render();return;}s.instances.push(value);s.config['switch.'+value+'.enable']=false;s.instance=value;this.go('config-instance');});});
  }else if(s.screen==='config-instance'){
   this.title.textContent='Switch '+s.instance;
   const fields=typeof revision_switch_fields!=='undefined'?revision_switch_fields:[];
   const entries=fields.length?fields:[{name:'enable',type:'boolean',default:false},{name:'output_pin',type:'pin',default:'nc'}];
   for(const item of entries){
    const field=item.name.replace(/^.*?\}\.?/,'').replace(/^switch\./,'').replace(/^[^.]+\.(?=enable|input_|output_|startup_|max_pwm|failsafe)/,'');const name=s.instance+'.'+field;
    const actual=records.find(entry=>entry.section==='switch'&&entry.name===name);
    const setting=actual?{...item,...actual}:{...item,name,section:'switch',default:literal_default(item.default)};
    const current=s.config['switch.'+name]??setting.default;this.button(field+': '+(current===''?'Not configured':String(current)),()=>this.edit_setting(setting));
   }

  }
  this.button('Back',()=>this.go(s.screen==='config-enum'?s.enum_origin:'config'),this.actions);
 }
 edit_setting(item){const s=this.state;s.editor_description=Array.isArray(item.description)?item.description.join(' '):String(item.description||'');if(item.type==='unknown'){s.notice=item.name+': metadata unknown; original value retained';this.render();return;}if(/\$\{|[<>]/.test(item.name)){s.notice='Template: choose a concrete instance before editing';this.render();return;}const key=(item.section||item.module||'Other')+'.'+item.name;const value=s.config[key]??item.default??'';const type=String(item.type).toLowerCase();
  if(type==='boolean'||type==='bool'){s.config[key]=!(value===true||value==='true');this.render();return;}
  const choices=item.valid_values;if((type==='enum'||type==='enumeration'||type==='choice')&&Array.isArray(choices)&&choices.length){s.enum_item=item;s.enum_origin=s.screen;this.go('config-enum');return;}
  const back=s.screen;const done=next=>{if(type==='integer'&&!Number.isInteger(next)){this.go(back);s.notice='Integer required; value unchanged';this.render();return;}s.config[key]=next;this.go(back);};if(type==='number'||type==='integer'||type==='float'||type==='decimal')this.numeric(value,done,item.name);else{s.draft=String(value);this.text('text',done);}
 }
 ini(){const sections={};for(const[key,value]of Object.entries(this.state.config)){const dot=key.indexOf('.');const section=key.slice(0,dot);(sections[section]??=[]).push(key.slice(dot+1)+' = '+String(value));}return '; Staged changes only — merge into retained source; not a replacement configuration\n'+(Object.entries(sections).map(([section,lines])=>'['+section+']\n'+lines.join('\n')).join('\n\n')||'; No local edits yet');}

 highlight(){for(let i=0;i<this.buttons.length;i++){this.buttons[i].classList.toggle('rv-focused',this.method!=='touch'&&i===this.state.focus);this.buttons[i].setAttribute('aria-description',this.method==='touch'?'Touch activation':'Activate with the physical controls');}if(this.method!=='touch')this.buttons[this.state.focus]?.scrollIntoView({block:'nearest',inline:'nearest'});}
 move(direction){if(!this.buttons.length)return;let index=this.state.focus;const delta=direction==='ArrowLeft'||direction==='ArrowUp'||direction==='previous'?-1:1;
  if(this.method==='arrows'&&direction.startsWith('Arrow')){const from=this.buttons[index].getBoundingClientRect();const fx=from.x+from.width/2,fy=from.y+from.height/2;let best=Infinity,chosen=-1;for(let i=0;i<this.buttons.length;i++){if(i===index)continue;const rect=this.buttons[i].getBoundingClientRect();const dx=rect.x+rect.width/2-fx,dy=rect.y+rect.height/2-fy;const primary=direction==='ArrowRight'?dx:direction==='ArrowLeft'?-dx:direction==='ArrowDown'?dy:-dy;const cross=direction==='ArrowRight'||direction==='ArrowLeft'?Math.abs(dy):Math.abs(dx);if(primary>1&&primary+cross*3<best){best=primary+cross*3;chosen=i;}}index=chosen<0?(index+delta+this.buttons.length)%this.buttons.length:chosen;}
  else index=(index+delta+this.buttons.length)%this.buttons.length;this.state.focus=index;this.highlight();
 }
 activate(){this.buttons[this.state.focus]?._rv_action();}
 render_hardware(){this.hardware.replaceChildren();if(this.method==='touch')return;const controls=this.method==='two'?[['Next',()=>this.move('next')],['Select',()=>this.activate()]]:this.method==='encoder'?[['Turn −',()=>this.move('previous')],['Turn +',()=>this.move('next')],['Press',()=>this.activate()]]:[['↑',()=>this.move('ArrowUp')],['←',()=>this.move('ArrowLeft')],['Select',()=>this.activate()],['→',()=>this.move('ArrowRight')],['↓',()=>this.move('ArrowDown')]];for(const[label,action]of controls){const button=element('button','rv-physical',label);button.type='button';button.addEventListener('click',action);this.hardware.append(button);}}
}
window.RevisionInput={number_valid,wifi_valid,styles:styles.map(([name])=>name),groups};
window.revision_demos=Array.from(document.querySelectorAll('.revision-demo'),root=>new Demo(root));
})();
