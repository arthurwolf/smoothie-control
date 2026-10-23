/* Predictive documentation keyboard. No persistence, network or secret learning. */
(() => {
'use strict';
const {Demo,element,groups}=window.AdvancedInput;
const alphabet='abcdefghijklmnopqrstuvwxyz', prior='etaoinshrdlucmfwygpbvkjxqz';
function token_context(text){const match=String(text).match(/[a-z][a-z0-9_-]*$/i);return {prefix:match?match[0].toLowerCase():'',start:match?String(text).length-match[0].length:String(text).length,original:match?match[0]:''};}
function load_model(){const source=window.AdvancedDictionary;return {version:source.version,entries:source.entries.map(item=>({word:item.word,weight:item.weight})),count:source.count};}
function predict(text,model){
 const context=token_context(text), scores=Object.fromEntries([...alphabet].map(letter=>[letter,0]));
 const matches=model.entries.filter(item=>item.word.startsWith(context.prefix));
 for(const item of matches){const next=item.word[context.prefix.length];if(next in scores)scores[next]+=item.weight;}
 const letters=[...alphabet].sort((a,b)=>scores[b]-scores[a]||prior.indexOf(a)-prior.indexOf(b));
 const completions=context.prefix?matches.filter(item=>item.word.length>context.prefix.length).sort((a,b)=>b.weight-a.weight||a.word.localeCompare(b.word)).slice(0,3).map(item=>item.word):[];
 return {...context,letters,scores,completions,matches:matches.length};
}
function complete(text,word){const context=token_context(text);const value=context.original===context.original.toUpperCase()&&context.original.length>1?word.toUpperCase():/^[A-Z]/.test(context.original)?word[0].toUpperCase()+word.slice(1):word;return String(text).slice(0,context.start)+value+' ';}
const old_go=Demo.prototype.go;
Demo.prototype.go=function(screen){if(screen==='text'&&this.state.screen!=='text')this.state.text_model=load_model();return old_go.call(this,screen);};
function keyboard_icon(button){button.classList.add('av-keyboard-toggle');button.title='Toggle orthogonal keyboard';button.setAttribute('aria-label','Toggle orthogonal keyboard');const label=button.querySelector('.av-label');if(label)label.textContent='';const ns='http://www.w3.org/2000/svg';const svg=document.createElementNS(ns,'svg');svg.setAttribute('viewBox','0 0 24 24');svg.setAttribute('aria-hidden','true');svg.setAttribute('fill','none');svg.setAttribute('stroke','currentColor');svg.setAttribute('stroke-width','1.7');for(const d of ['M4 5h16a1 1 0 0 1 1 1v12a1 1 0 0 1-1 1H4a1 1 0 0 1-1-1V6a1 1 0 0 1 1-1z','M6 8h1m3 0h1m3 0h1m3 0h0M6 11h1m3 0h1m3 0h1m3 0h0M7 15h10']){const path=document.createElementNS(ns,'path');path.setAttribute('d',d);svg.append(path);}button.prepend(svg);}
Demo.prototype.keyboard=function(){
 const s=this.state,secret=this.kind==='wifi';
 // Passwords get alphabet restrictions only: no dictionary model, suggestions or learning.
 if(!secret&&!s.text_model)s.text_model=load_model();
 const prediction=secret?null:predict(s.draft,s.text_model);
 const ranked=prediction?prediction.letters:[...prior];
 let group=s.group;if(!['Common','Rare','All letters','Numbers','Symbols'].includes(group))group=s.group='Common';
 const limited=secret&&s.style!==null;let chars=limited?s.style:group==='Common'?ranked.slice(0,20).join(''):group==='Rare'?ranked.slice(20).join(''):group==='All letters'?alphabet:groups[group];
 const choose=(name)=>{s.group=name;s.bank=0;s.two_bank=true;s.focus=0;this.render();};
 if(!limited){for(const name of ['Common','Rare','All letters','Numbers','Symbols'])this.button(name,()=>choose(name),this.nav,name===group?'is-active':'');}
 else {this.button('All characters',()=>{s.style=null;s.group='Common';s.bank=0;this.render();},this.nav);this.button('Password styles',()=>this.go('styles'),this.nav);}
 const orthogonal=Boolean(s.orthogonal&&this.size>=320);
 if(this.size>=320){const toggle=this.button('Keyboard',()=>{s.orthogonal=!s.orthogonal;s.bank=0;s.focus=0;this.render();},this.nav);keyboard_icon(toggle);toggle.setAttribute('aria-pressed',String(orthogonal));}
 if(prediction&&prediction.completions.length){const suggestions=element('div','av-completions');this.body.append(suggestions);for(const word of prediction.completions){const button=this.button(word,()=>{s.draft=complete(s.draft,word);s.bank=0;this.render();},suggestions,'av-completion');button.title='Complete current word: '+word;}}
 const keys=element('div','av-text-keys');this.body.append(keys);this.body.classList.add('av-predictive-body');
 const key=(char,parent=keys,big=false)=>{const label=char===' '?'Space':s.upper?char.toUpperCase():char;const button=this.button(label,()=>{s.draft+=s.upper?char.toUpperCase():char;s.bank=0;this.render();},parent,big?'av-likely':'');button._av_region='body';button._rv_region='body';button.dataset.character=char;return button;};
 if(orthogonal){
  const rows=!limited&&['Common','Rare','All letters'].includes(group)?['qwertyuiop','asdfghjkl','zxcvbnm']:Array.from({length:Math.ceil(chars.length/10)},(_,index)=>chars.slice(index*10,(index+1)*10));
  keys.classList.add('av-orthogonal');for(const row of rows){const line=element('div','av-orthogonal-row');keys.append(line);for(const char of row)key(char,line);for(let i=row.length;i<10;i++){const gap=element('span','av-key-placeholder');gap.setAttribute('aria-hidden','true');line.append(gap);}}
 }else if(this.size===480&&!limited&&group==='Common'){
  keys.classList.add('av-prediction-weighted');const likely=element('div','av-prediction-large'),rest=element('div','av-prediction-small');keys.append(likely,rest);[...chars].forEach((char,index)=>key(char,index<4?likely:rest,index<4));
 }else{
  const capacity=this.size<=320?8:20;
  if(chars.length>capacity){const banks=Math.ceil(chars.length/capacity);s.bank=Math.min(s.bank||0,banks-1);for(let i=0;i<banks;i++){const slice=chars.slice(i*capacity,(i+1)*capacity);this.button(slice,()=>{s.bank=i;s.two_bank=true;s.focus=0;this.render();},this.nav,s.bank===i?'is-active':'');}chars=chars.slice(s.bank*capacity,(s.bank+1)*capacity);}
  keys.classList.add('av-prediction-grid');keys.style.gridTemplateColumns='repeat('+ (this.size<=320?4:5)+',minmax(0,1fr))';for(const char of chars)key(char);
 }
 this.button('Case',()=>{s.upper=!s.upper;this.render();},this.nav);
 this.button('Space',()=>{s.draft+=' ';s.bank=0;this.render();},this.actions);
 this.button('Delete',()=>{s.draft=s.draft.slice(0,-1);s.bank=0;this.render();},this.actions);
 this.button('Review',()=>this.go('review'),this.actions);this.button('Cancel',()=>this.cancel(),this.actions);
 if(secret)this.button(s.show?'Hide':'Show',()=>{s.show=!s.show;this.render();},this.nav);
 else {this.help.textContent=s.notice||s.text_model.count+' words in editor RAM · '+(prediction.prefix?'“'+prediction.prefix+'”: '+prediction.matches+' matches':'English + CNC + electronics')+' · all letters always available';this.help.title='Next-letter scores sum the editorial weights of matching words. Zero-match fallback uses a fixed English letter order; the All letters group is always complete. The list is an authored demonstration, not measured typing performance.';}
};
window.AdvancedText={token_context,predict,complete,load_model,alphabet,prior};
})();
