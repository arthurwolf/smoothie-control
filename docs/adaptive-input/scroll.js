/* Chapter12: continuous lists for every current input; historical demos retain their behavior. */
(() => {
'use strict';
const {Demo}=window.AdvancedInput;
const active=demo=>demo.root.dataset.scrolling==='true';
/** Reveal only inside this viewport; never move the surrounding documentation page. */
function reveal(viewport,item){
 const bounds=viewport.getBoundingClientRect(),row=item.getBoundingClientRect();
 const top=bounds.top+viewport.clientTop,left=bounds.left+viewport.clientLeft;
 if(row.top<top)viewport.scrollTop+=row.top-top;
 else if(row.bottom>top+viewport.clientHeight)viewport.scrollTop+=row.bottom-top-viewport.clientHeight;
 if(row.left<left)viewport.scrollLeft+=row.left-left;
 else if(row.right>left+viewport.clientWidth)viewport.scrollLeft+=row.right-left-viewport.clientWidth;
}
/** Separate positions for different destinations, searches and details. */
function key(demo){const s=demo.state,p=s.pin||{};return [s.screen,s.section,s.family,s.rf_detail?.title,p.region,p.connector,p.query].join('|');}
const old_highlight=Demo.prototype.highlight;
Demo.prototype.highlight=function(){
 if(!active(this))return old_highlight.call(this);
 if(this._sc_rendering)return;
 if(this._sc_last_key){this._sc_focus_positions??=new Map();this._sc_focus_positions.set(this._sc_last_key,this.state.focus);}
 for(let i=0;i<this.buttons.length;i++){
  this.buttons[i].classList.toggle('av-focused',this.method!=='touch'&&i===this.state.focus);
  this.buttons[i].setAttribute('aria-description',this.method==='touch'?'Touch activation':'Activate with the physical controls');
 }
 if(this.method==='touch')return;
 const target=this.buttons[this.state.focus];if(!target)return;
 const viewport=target.closest('.sc-viewport');if(viewport)reveal(viewport,target);
};
const old_render=Demo.prototype.render;
Demo.prototype.render=function(){
 if(!active(this))return old_render.call(this);
 const destination=key(this);
 for(const save of this._sc_save||[])save();
 const requested_focus=this._sc_last_key!==destination?(this._sc_focus_positions?.get(destination)??this.state.focus??0):(this.state.focus||0);
 this._sc_rendering=true;try{old_render.call(this);}finally{this._sc_rendering=false;}
 this._sc_last_key=destination;
 // Retire historical page observers before exposing all original rows and controls.
 for(const cleanup of this._rf_cleanup||[])cleanup();this._rf_cleanup=[];
 for(const node of this.device.querySelectorAll('.rf-pages,.rf-nav-page'))node.remove();
 const content=this.body.querySelector('.rf-list-content');
 if(content){for(const entry of content.children){entry.hidden=false;entry.style.height='';}}
 for(const entry of this.nav.children){entry.hidden=false;if(entry.textContent.length>10)entry.classList.add('sc-long-control');}
 this.buttons=(this._rf_all_buttons||this.buttons).filter(button=>button.isConnected&&!button.disabled&&!button.closest('[hidden]'));
 for(const row of this.body.querySelectorAll('.rp-info-line,.rf-detail-entry')){
  row.classList.add('sc-reading-row');row.tabIndex=-1;row._av_action=()=>{};this.buttons.push(row);
 }
 // Keep reading rows before actions in encoder/two-button traversal order.
 this.buttons.sort((a,b)=>a.compareDocumentPosition(b)&Node.DOCUMENT_POSITION_FOLLOWING?-1:1);
 this.state.focus=Math.max(0,Math.min(requested_focus,this.buttons.length-1));
 const list_key=key(this);this._sc_positions??=new Map();this._sc_save=[];
 if(!this._sc_events){
  this._sc_events=true;
  this.root.querySelector('.av-reset')?.addEventListener('click',()=>{this._sc_positions.clear();this._sc_focus_positions?.clear();this._sc_last_key=null;this._sc_save=[];},{capture:true});
  this.device.addEventListener('pointerdown',event=>{const index=this.buttons.findIndex(button=>button===event.target.closest('button'));if(index>=0){this.state.focus=index;this.highlight();}},{capture:true});
 }
 const regions=[...this.device.querySelectorAll('.rf-list-content,.sc-list,.av-nav')];
 if(this.body.classList.contains('av-list')&&!content)regions.push(this.body);
 regions.forEach((region,index)=>{
  region.classList.add('sc-viewport');region.tabIndex=0;
  region.setAttribute('role','region');region.setAttribute('aria-label',region===this.nav?'Input controls — scroll horizontally':'Choices and information — scroll to browse');
  const position_key=list_key+'|'+index,saved=this._sc_positions.get(position_key);
  if(saved){region.scrollTop=saved.top;region.scrollLeft=saved.left;}
  const save=()=>this._sc_positions.set(position_key,{top:region.scrollTop,left:region.scrollLeft});
  this._sc_save.push(save);region.addEventListener('scroll',save,{passive:true});
  region.addEventListener('keydown',event=>{
   if(event.target!==region)return;
   const vertical=region!==this.nav,amount=event.key==='ArrowDown'||event.key==='ArrowRight'?44:event.key==='ArrowUp'||event.key==='ArrowLeft'?-44:0;
   if(amount){event.preventDefault();event.stopPropagation();if(vertical)region.scrollTop+=amount;else region.scrollLeft+=amount;}
  });
 });
 const fit=()=>{window.RefinementFit.fit_device(this);if(this.method!=='touch')this.highlight();};
 const observer=new ResizeObserver(fit);observer.observe(this.device);this._rf_cleanup.push(()=>observer.disconnect());
 let frame=requestAnimationFrame(()=>{fit();this.highlight();});this._rf_cleanup.push(()=>cancelAnimationFrame(frame));
 this.highlight();
};
window.AdaptiveScroll=Object.freeze({reveal,key});
})();
