/* Chapter11 interactions. Drafts stay local; no machine I/O or persistence. */
(() => {
'use strict';
const {Demo,element,catalogue,number_valid}=window.AdvancedInput,P=Demo.prototype;
const active=demo=>demo.root.dataset.refinement==='true';
function command_line(s){return [(s.command_prefix&&s.command_prefix!==s.command)?s.command_prefix:'',s.command,...Object.entries(s.axes||{}).map(([k,v])=>k+v),s.command==='G1'&&s.feed!==undefined?'F'+s.feed:''].filter(Boolean).join(' ');}
function accept_number(demo){const s=demo.state;if(!number_valid(s.draft)){s.notice='Enter a finite number';demo.render();return;}if(s.number_return){const done=s.number_return;s.number_return=null;done(Number(s.draft));}else{s.notice='Accepted locally: '+s.draft;demo.go('number');}}
const old_text=P.text;
P.text=function(screen='text',callback=null){if(active(this)&&this.kind==='gcode')this.state.rf_text_origin=this.state.screen;return old_text.call(this,screen,callback);};
const old_go=P.go;
P.go=function(screen){
 if(active(this)&&this.kind==='gcode'&&screen==='review'){
  const s=this.state;
  if(s.number_return){accept_number(this);return;}
  if(s.text_return){s.rf_raw=['gcode','gcode-ready'].includes(s.rf_text_origin);const done=s.text_return;s.text_return=null;done(s.draft);return;}
  s.raw_command=s.review_text||s.draft||command_line(s);s.notice='Draft ready · never sent';return old_go.call(this,'gcode-ready');
 }
 if(active(this)&&this.kind==='gcode'&&screen==='gcode-axis')this.state.rf_raw=false;
 return old_go.call(this,screen);
};
const old_presets=P.presets;
P.presets=function(){
 if(!active(this))return old_presets.call(this);
 const s=this.state;this.title.textContent=s.editor_title||'Choose a number';this.body.classList.add('av-grid','rf-presets');
 const count=Number(this.root.querySelector('.av-count')?.value||8);
 const contextual=this.kind==='gcode';const values=contextual?([...new Set([s.draft,'0','1','10','100'].filter(x=>x!==''))]):Array.from({length:count},(_,i)=>String([1,5,10,100,0.01,0.1,0.5,25,50,250,500,1000,2500,5000][i%14]));
 for(const value of values)this.button(value,()=>{s.draft=value;if(contextual)accept_number(this);else this.go('review');});
 this.button('Custom',()=>this.go('keypad'),this.actions);this.button('Cancel',()=>this.cancel(),this.actions);
};
const old_keypad=P.keypad;
P.keypad=function(){
 if(!active(this)||this.kind!=='gcode')return old_keypad.call(this);
 const s=this.state;this.title.textContent=s.editor_title||'Number';this.body.classList.add('av-keypad','av-grid');
 for(const value of ['7','8','9','4','5','6','1','2','3','±','0','.'])this.button(value,()=>{if(value==='±')s.draft=s.draft.startsWith('-')?s.draft.slice(1):'-'+s.draft;else if(value!=='.'||!s.draft.includes('.'))s.draft+=value;this.render();});
 this.button('Delete',()=>{s.draft=s.draft.slice(0,-1);this.render();},this.actions);this.button('Clear',()=>{s.draft='';this.render();},this.actions);
 this.button('Apply value',()=>accept_number(this),this.actions);this.button('Cancel',()=>this.cancel(),this.actions);
 this.help.textContent='The complete command stays visible; values apply directly.';
};
const old_gcode=P.gcode;
P.gcode=function(){
 if(!active(this))return old_gcode.call(this);
 const s=this.state;
 if(s.screen==='gcode-ready'){
  this.title.textContent='Command draft';this.output.textContent=s.raw_command||command_line(s);this.body.classList.add('av-list');
  this.rich_button('Edit command','Return to parameters; nothing is sent',()=>{if(s.rf_raw){s.draft=s.raw_command;this.text('text',value=>{s.raw_command=value;this.go('gcode-ready');});}else this.go(s.command==='G0'||s.command==='G1'?'gcode-axis':'gcode-parameters');});
  this.rich_button('New command','Start a different local draft',()=>{s.command_prefix='';s.axes={};s.feed=undefined;s.raw_command='';this.go('gcode');});
  this.button('Back',()=>this.go('gcode'),this.actions);return;
 }
 old_gcode.call(this);
 if(s.screen==='gcode-axis'){
  this.output.textContent=command_line(s);
  // Each parameter returns immediately to the full line. Feed is an editable parameter, not a forced wizard step.
  const old=[...this.body.children];for(const node of old)node.remove();this.buttons=this.buttons.filter(b=>!old.includes(b));
  for(const axis of ['X','Y','Z'])this.rich_button(axis+' = '+(s.axes[axis]??'—'),'Current machine units',()=>this.numeric(s.axes[axis]??'',value=>{s.axes[axis]=value;this.go('gcode-axis');},axis+' · current units'));
  if(s.command==='G1')this.rich_button('F = '+(s.feed??'—'),'Feed rate in current units/min',()=>this.numeric(s.feed??'',value=>{if(value<=0){s.notice='Feed rate must be positive';this.go('gcode-axis');s.notice='Feed rate must be positive';this.render();return;}s.feed=value;this.go('gcode-axis');},'Feed · units/min'));
  this.button('Finish draft',()=>{if(!Object.keys(s.axes).length){s.notice='Choose at least one axis';this.render();return;}s.raw_command=command_line(s);this.go('gcode-ready');},this.actions);
 }else if(s.screen==='gcode-parameters')this.output.textContent=command_line(s);
};
const old_button=P.button;
P.button=function(label,action,parent=this.body,class_name=''){
 if(active(this)&&this.kind==='gcode'&&/^Review/.test(label))label=label.replace(/^Review/,'Finish');
 return old_button.call(this,label,action,parent,class_name);
};
const old_styles=P.style_menu;
P.style_menu=function(){
 if(!active(this)||this.kind!=='wifi')return old_styles.call(this);
 this.title.textContent='Recognize your password';this.output.textContent='Illustrative examples — never actual passwords';this.body.classList.add('av-list','av-style-list');
 this.rich_button('jardin-lune-foret','French word entry · optional local spelling aid',()=>{this.state.french_words=true;this.state.style='abcdefghijklmnopqrstuvwxyz- _';this.state.style_name='French words';this.state.bank=0;this.go('wifi');},this.body,'rf-french-choice');
 for(const [name,example,alphabet,hint]of window.AdvancedInput.password_styles)this.rich_button(example,name+' · '+hint,()=>{this.state.french_words=false;this.state.style=alphabet;this.state.style_name=name;this.state.bank=0;this.go('wifi');},this.body,'av-password-card');
 this.button('Cancel',()=>this.cancel(),this.actions);
};
const fr_words=window.RefinementFrench.words.split(' ');
function french_context(text){const match=String(text).match(/[A-Za-z]+$/);return {prefix:match?.[0]||'',start:match?text.length-match[0].length:text.length};}
function french_matches(text){
 const {prefix}=french_context(text);if(!prefix||prefix!==prefix.toLowerCase())return [];
 // Editorial conveniences for entering an existing phrase, never a password generator or frequency claim.
 const familiar=['jardin','lune','table','jour','lapin','fleur','sourire','maison','soleil','arbre','nuage','rivage','montagne','orange','cheval'];
 const out=familiar.filter(word=>word.startsWith(prefix)&&word.length>prefix.length&&fr_words.includes(word)).slice(0,3);
 let lo=0,hi=fr_words.length;while(lo<hi){const mid=(lo+hi)>>1;if(fr_words[mid]<prefix)lo=mid+1;else hi=mid;}
 for(let i=lo;i<fr_words.length&&out.length<3&&fr_words[i].startsWith(prefix);i++)if(fr_words[i].length>prefix.length&&!out.includes(fr_words[i]))out.push(fr_words[i]);return out;
}
const old_keyboard=P.keyboard;
P.keyboard=function(){
 if(!active(this)||this.kind!=='wifi')return old_keyboard.call(this);
 const s=this.state;if(!s.french_words)return old_keyboard.call(this);
 // Secrets are neither learned nor persisted. Suggestions are opt-in and visible only while Show is enabled.
 this.title.textContent='French word passphrase';this.body.classList.add('av-predictive-body');
 this.button('All characters',()=>{s.french_words=false;s.style=null;s.bank=0;this.render();},this.nav);
 this.button('Password styles',()=>this.go('styles'),this.nav);
 this.button(s.show?'Hide':'Show',()=>{s.show=!s.show;this.render();},this.nav);
 if(s.show){const words=french_matches(s.draft);if(words.length){const box=element('div','av-completions');this.body.append(box);for(const word of words)this.button(word,()=>{s.draft=s.draft.slice(0,french_context(s.draft).start)+word;s.bank=0;this.render();},box,'av-completion');}}
 const keys=element('div','av-text-keys av-prediction-grid');keys.style.gridTemplateColumns='repeat(4,minmax(0,1fr))';this.body.append(keys);
 const alphabet='abcdefghijklmnopqrstuvwxyz';const capacity=this.size<=320?8:12;const pages=Math.ceil(26/capacity);s.bank=(s.bank||0)%pages;
 for(const char of alphabet.slice(s.bank*capacity,(s.bank+1)*capacity))this.button(char,()=>{s.draft+=char;this.render();},keys);
 this.button('Letters '+(s.bank+1)+'/'+pages,()=>{s.bank=(s.bank+1)%pages;this.render();},this.nav);
 for(const sep of ['-',' ','_'])this.button(sep===' '?'Space':sep,()=>{s.draft+=sep;this.render();},this.actions);
 this.button('Delete',()=>{s.draft=s.draft.slice(0,-1);this.render();},this.actions);this.button('Review',()=>this.go('review'),this.actions);this.button('Cancel',()=>this.cancel(),this.actions);
 this.help.textContent=s.show?'Local French spelling aid · not an ISP password pool':'Show to enable word suggestions · no learning';
};
const old_render=P.render;
P.render=function(){old_render.call(this);if(!active(this))return;this.root._refinement_demo=this;
 for(const toggle of this.device.querySelectorAll('.av-keyboard-toggle')){const icons=toggle.querySelectorAll('svg');for(let i=1;i<icons.length;i++)icons[i].remove();}
 if(this.kind==='gcode'&&['presets','keypad','text'].includes(this.state.screen)){this.output.textContent=command_line(this.state)+(this.state.screen==='text'?' · '+this.state.draft:' · '+(this.state.editor_title||'value')+' = '+this.state.draft);}
};
window.InputRefinement=Object.freeze({active,command_line,french_context,french_matches,accept_number});
})();
