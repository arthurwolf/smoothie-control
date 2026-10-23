/* New chapters only. Local, staged interactions; no machine connection. */
(() => {
'use strict';
const {Demo,element,catalogue}=window.AdvancedInput;
const P=Demo.prototype;
const icon_paths={Delete:'M10 5h10v14H10L3 12z M12 9l5 6m0-6l-5 6',Cancel:'M6 6l12 12M6 18L18 6',Done:'M5 12l4 4L19 6',Review:'M9 5H5v14h14V5h-4M9 3h6v4H9z M8 12h8m-8 4h5',Edit:'M16 3l5 5-12 12H4v-5zM14 5l5 5',Back:'M19 12H5m6-6-6 6 6 6',Space:'M4 9v6h16V9',Case:'M3 18L9 5l6 13M5 14h8m4-5h4m-4 4h4m-2-4v9',Show:'M2 12s4-7 10-7 10 7 10 7-4 7-10 7-10-7-10-7zM10 10a3 3 0 1 0 4 4',Hide:'M3 3l18 18M3 12s4-7 9-7c5 0 9 7 9 7M3 12s4 7 9 7c2 0 4-1 5-2',More:'M5 12h.01M12 12h.01M19 12h.01',Reset:'M4 11a8 8 0 1 1 2 7M4 4v7h7',Custom:'M8 4h12v16H4V8zM8 8h8m-8 4h8m-8 4h4',Search:'M10 3a7 7 0 1 0 0 14 7 7 0 0 0 0-14M15 15l6 6',Keyboard:'M3 5h18v14H3zM6 9h1m3 0h1m3 0h1m3 0h1M6 12h1m3 0h1m3 0h1m3 0h1M7 16h10'};
function icon(name){const svg=document.createElementNS('http://www.w3.org/2000/svg','svg');svg.setAttribute('viewBox','0 0 24 24');svg.setAttribute('aria-hidden','true');svg.classList.add('av-icon');const path=document.createElementNS(svg.namespaceURI,'path');path.setAttribute('d',icon_paths[name]||icon_paths.Edit);svg.append(path);return svg;}
window.AdvancedInput.icon=icon;
const original_button=P.button;
P.button=function(label,action,parent=this.body,class_name=''){
 const b=original_button.call(this,label,action,parent,class_name);b.setAttribute('aria-label',label);b.title=label;
 const name=Object.keys(icon_paths).find(key=>label===key||label.startsWith(key+' '));
 if(name){b.prepend(icon(name));b.classList.add('av-has-icon');if(['Delete','Cancel','Done','Review','Edit','Back','Space','Case','Show','Hide','More','Reset'].includes(name)){b.classList.add('av-icon-action');b.dataset.icon=name;}}
 return b;
};
function summary(text){return (Array.isArray(text)?text.join(' '):String(text||'')).replace(/[`*_]/g,'').trim();}
P.rich_button=function(primary,secondary,action,parent=this.body,class_name=''){
 const b=this.button(primary,action,parent,'av-rich '+class_name);const label=b.querySelector('.av-label');label.textContent='';label.append(element('strong','',primary),element('small','',summary(secondary)));b.dataset.help=summary(secondary);b.title=primary+' — '+summary(secondary);return b;
};
const original_highlight=P.highlight;
P.highlight=function(){original_highlight.call(this);const b=this.buttons[this.state.focus];if(this.method!=='touch'&&b?.dataset.help)this.help.textContent=b.dataset.help;};
const original_render=P.render;
P.render=function(){original_render.call(this);this.device.dataset.screen=this.state.screen;this.device.dataset.persistent=this.root.querySelector('.av-position')?.value||'bottom';
 for(const region of [this.nav,this.actions])region.hidden=!region.children.length;
 this.body.querySelectorAll('[data-help]').forEach(b=>{b.addEventListener('focus',()=>{this.help.textContent=b.dataset.help;});b.addEventListener('pointerenter',()=>{this.help.textContent=b.dataset.help;});});
 this.root.dispatchEvent(new CustomEvent('av-render',{bubbles:true}));
};
const original_cancel=P.cancel;
P.cancel=function(){if(this.state.pin&&(this.state.screen==='text'||this.state.screen==='review')){this.state.text_return=null;this.state.number_return=null;this.go('pin-options');return;}original_cancel.call(this);};
const password_styles=[
 ['None of these','Any characters',null,'Unrestricted input'],
 ['Digits','4827163950','0123456789','Numeric label / custom'],
 ['Long digits','48271 63950 28416 73095','0123456789','Twenty-digit style; spaces are visual grouping'],
 ['Lowercase hex','a7f09c2e184bd630','0123456789abcdef','Hexadecimal'],
 ['Uppercase hex','A7F09C2E184BD630','0123456789ABCDEF','Hexadecimal'],
 ['Mixed label','k7W4m9Q2r8T6',null,'Mixed-case manufacturer labels'],
 ['Lowercase + digits','m7k4r9t2p6w8','abcdefghijklmnopqrstuvwxyz0123456789','Printed key'],
 ['Uppercase + digits','M7K4R9T2P6W8','ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789','Printed key'],
 ['Lowercase letters','cedarpineoak','abcdefghijklmnopqrstuvwxyz','Letters only'],
 ['Uppercase letters','CEDARPINEOAK','ABCDEFGHIJKLMNOPQRSTUVWXYZ','Letters only'],
 ['Mixed-case letters','CedarPineOak','abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ','Case-sensitive words'],
 ['Words with spaces','cedar river lantern','abcdefghijklmnopqrstuvwxyz ','Passphrase'],
 ['Hyphenated words','cedar-river-lantern','abcdefghijklmnopqrstuvwxyz-','Passphrase'],
 ['Underscored words','cedar_river_lantern','abcdefghijklmnopqrstuvwxyz_','Passphrase'],
 ['Dotted words','cedar.river.lantern','abcdefghijklmnopqrstuvwxyz.','Passphrase'],
 ['Words + digits','cedar42river7','abcdefghijklmnopqrstuvwxyz0123456789','Custom passphrase'],
 ['Capital words + digits','Cedar42River7',null,'Custom passphrase'],
 ['Words + symbols','Cedar!River#7',null,'Custom mixed characters'],
 ['Grouped hexadecimal','A7F0-9C2E-184B','0123456789ABCDEF-','Hyphens are literal'],
 ['Base64 characters','Q2VkYXI3Lw==','ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/=','Encoded-looking string'],
 ['Long raw key','a7f09c2e… (64 hex)','0123456789abcdef','WPA2 raw hexadecimal key'],
 ['Printed punctuation','m7@K4!r9#T2',null,'Punctuation and mixed case']
];
P.style_menu=function(){this.title.textContent='Recognize your password';this.output.textContent='Illustrative examples — never actual passwords';this.body.classList.add('av-list','av-style-list');password_styles.forEach(([name,example,alphabet,hint],i)=>{this.rich_button(example,name+' · '+hint,()=>{this.state.style=alphabet;this.state.style_index=i;this.state.style_name=name;this.state.bank=0;this.go('wifi');},this.body,'av-password-card');});this.button('Cancel',()=>this.cancel(),this.actions);};
window.AdvancedInput.password_styles=password_styles;
const group_descriptions={general:'Operating mode and machine behavior',motion_control:'Machine geometry and movement planning',actuator:'Motor pins, step scales and travel limits',switch:'Named inputs, outputs and auxiliary controls',extruder:'Extrusion motion and filament settings','temperature control':'Heaters, sensors and temperature regulation',endstops:'Homing switches and axis reference',zprobe:'Probe pin and measurement behavior',network:'Ethernet addressing and network services',spindle:'Spindle control and speed',laser:'Laser power and modulation',current_control:'Stepper driver current',voltage_monitor:'Supply voltage measurement',pwm:'PWM frequencies and output channels'};
Object.assign(group_descriptions, {
 consoles:'USB serial interfaces for host programs and terminals',
 'uart console':'Hardware serial console and communication settings',
 'motion control':'Movement speeds, acceleration and machine geometry',
 planner:'Motion buffering and cornering behavior',
 tmc2590:'TMC2590 stepper-driver configuration',
 tmc2660:'TMC2660 stepper-driver configuration',
 'current control':'Stepper motor current settings',
 'temperature switch':'Outputs controlled by temperature thresholds',
 'kill button':'Emergency input configuration',
 pwm1:'Frequency for channels on PWM timer 1',
 pwm2:'Frequency for channels on PWM timer 2',
 'three point leveling strategy':'Plane compensation from three probe locations',
 'delta calibration strategy':'Calibration parameters for delta geometry',
 'delta grid leveling strategy':'Grid-based surface compensation for delta machines',
 'cartesian grid leveling strategy':'Grid-based surface compensation for Cartesian machines'
});
const machine_shapes={cartesian:'M5 19V5h14v14zM5 12h14M12 5v14',corexy:'M4 4h16v16H4zM4 4l16 16M20 4L4 20M8 12h8',linear_delta:'M12 2L3 20h18zM12 2v11M3 20l9-7 9 7',rotary_delta:'M12 3L3 19h18zM5 6l7 7 7-7M12 13v7',scara:'M4 20V8l8-5 8 8-7 8M3 20h5',hbot:'M4 3v18M20 3v18M4 6h16M4 18h16M12 6v12',rotatable_cartesian:'M5 19V5h14v14zM4 12h16M12 4v16M7 7l10 10'};
// Firmware/src/robot/Robot.cpp:193-209 maps these aliases to the same solutions.
Object.assign(machine_shapes,{rostock:machine_shapes.linear_delta,kossel:machine_shapes.linear_delta,delta:machine_shapes.linear_delta,morgan:machine_shapes.scara,corexz:'M4 20V4h16v16M4 4l16 16M20 4L4 20M2 12h5M12 17v5'});
function machine_icon(value){const svg=icon('Edit');svg.classList.add('av-machine-icon');svg.querySelector('path').setAttribute('d',machine_shapes[value]||machine_shapes.cartesian);return svg;}
const original_config=P.config;
P.config=function(){const s=this.state,records=this.settings();
 if(s.screen==='config'){
  this.title.textContent='Machine configuration';this.output.textContent=Object.keys(s.config).length+' staged changes';this.body.classList.add('av-list');
  for(const section of [...new Set(records.map(x=>x.section))])this.rich_button(section,group_descriptions[section]||'Settings in this configuration section',()=>{s.section=section;this.go('config-section');});
  this.rich_button('Switch instances','Add or edit named auxiliary controls',()=>this.go('config-switches'));
  this.button('Review INI',()=>{s.review_text=this.ini();this.go('review');},this.actions);
 }else if(s.screen==='config-section'){
  this.title.textContent='['+s.section+']';this.output.textContent=group_descriptions[s.section]||'Choose a setting';this.body.classList.add('av-list','av-setting-list');
  for(const item of records.filter(x=>x.section===s.section))this.setting_row(item);
  this.button('Back',()=>this.go('config'),this.actions);this.button('Review INI',()=>{s.review_text=this.ini();this.go('review');},this.actions);
 }else if(s.screen==='config-enum'&&s.enum_item?.name==='arm_solution'){
  this.title.textContent='Machine kinematics';this.output.textContent='Choose how the axes move';this.body.classList.add('av-machine-grid');
  for(const choice of s.enum_item.valid_values){const value=String(typeof choice==='object'?choice.value:choice).replace(/^['"]|['"]$/g,'');const b=this.rich_button(value.replaceAll('_',' '),{cartesian:'Independent X, Y and Z',corexy:'Two coupled belt motors',linear_delta:'Three vertical towers',rotary_delta:'Three rotating arms',scara:'Articulated planar arm',hbot:'H-shaped belt arrangement',rotatable_cartesian:'Rotated Cartesian axes',corexz:'Coupled X and Z belt motors',morgan:'Morgan articulated SCARA arm',rostock:'Linear delta · Rostock alias',kossel:'Linear delta · Kossel alias',delta:'Linear delta · generic alias'}[value]||'Source-defined machine geometry',()=>{s.config[s.enum_item.section+'.'+s.enum_item.name]=value;this.go(s.enum_origin);});b.prepend(machine_icon(value));}
  this.button('Back',()=>this.go(s.enum_origin),this.actions);
 }else original_config.call(this);
};
P.setting_row=function(item){const s=this.state,key=item.section+'.'+item.name,value=s.config[key]??item.default??'',changed=Object.hasOwn(s.config,key),bool=/^(boolean|bool)$/.test(item.type);const row=element('div','av-setting-row'+(changed?' av-dirty':''));this.body.append(row);
 const b=this.button('Edit '+item.name,()=>this.edit_setting(item),row,'av-rich av-setting-main');b.replaceChildren();b.append(element('code','av-setting-name',item.name),element('code','av-setting-value',String(value)),icon(bool?'Done':'Edit'));b.dataset.help=summary(item.description)+(item.type==='unknown'?' · Unknown type; original preserved':'');b.title=item.name+' = '+value+' · '+b.dataset.help;
 if(bool){b.setAttribute('role','switch');b.setAttribute('aria-checked',String(value===true||value==='true'));b.classList.add('av-switch');}
 if(item.type==='unknown'){b.append(element('small','av-unknown','Read only'));}
 if(changed)this.button('Reset '+item.name,()=>{delete s.config[key];this.render();},row,'av-row-reset');
};
const original_edit=P.edit_setting;
P.edit_setting=function(item){if(item.type==='pin'&&this.open_pin){const key=item.section+'.'+item.name,origin=this.state.screen;this.open_pin(String(this.state.config[key]??item.default??'nc'),value=>{this.state.config[key]=value;this.go(origin);},origin);return;}original_edit.call(this,item);};
const original_gcode=P.gcode;
P.gcode=function(){const s=this.state;
 if(s.screen==='gcode'){
  this.title.textContent='Command composer';this.output.textContent=s.command_prefix?'Prefix: '+s.command_prefix:'Choose a command';this.body.classList.add('av-list');
  for(const family of ['G','M'])this.rich_button(family+' commands',family==='G'?'Movement, coordinates and probing':'Machine, temperature and peripheral controls',()=>{s.family=family;this.go('gcode-list');});
  this.rich_button('Raw command','Type G0, G1, G90 G0 or any command',()=>{s.draft='';this.text('text',value=>{const match=value.trim().match(/^(?:(G9[01])\s*)?(G[01])\s*$/i);if(match){s.command_prefix=(match[1]||'').toUpperCase();s.command=match[2].toUpperCase();s.axes={};this.go('gcode-axis');}else{s.review_text=value;this.go('review');}});});
 }else if(s.screen==='gcode-list'){
  this.title.textContent=s.family+' commands';this.output.textContent='Focus a command for more detail';this.body.classList.add('av-list');const records=catalogue[s.family==='G'?'gcodes':'mcodes']||{};
  for(const name of Object.keys(records).sort((a,b)=>parseFloat(a.slice(1))-parseFloat(b.slice(1))))this.rich_button(name,summary(records[name].description),()=>{s.command=name;s.axes={};if(name==='G0'||name==='G1'){this.go('gcode-axis');}else if(name==='G90'||name==='G91'){s.command_prefix=name;this.go('gcode-prefix');}else{s.parameters=records[name].parameters||[];this.go('gcode-parameters');}});
  this.button('Back',()=>this.go('gcode'),this.actions);
 }else if(s.screen==='gcode-prefix'){
  this.title.textContent=s.command_prefix+' · optional continuation';this.output.textContent='Use alone or add a movement';this.body.classList.add('av-grid');
  for(const code of ['G0','G1'])this.button(code,()=>{s.command=code;s.axes={};this.go('gcode-axis');});
  this.button('Review',()=>{s.review_text=s.command_prefix;this.go('review');});this.button('Back',()=>{s.command_prefix='';this.go('gcode');},this.actions);
 }else original_gcode.call(this);
};
})();
