/* Reusable DOM text fitting and whole-row pagination for chapter11 only. */
(() => {
'use strict';
const {Demo,element}=window.AdvancedInput;
/** Fit a semantic label within its actual content box; SVGs remain independent. */
function fit_text(slot,max=18){
 if(!slot.isConnected||!slot.getClientRects().length||getComputedStyle(slot).display==='none')return true;
 const label=slot.querySelector(':scope > .av-label')||slot;
 if(slot.matches('.av-icon-action,.av-keyboard-toggle'))return true;
 const style=getComputedStyle(slot),gap=parseFloat(style.columnGap)||0;
 const icons=[...slot.children].filter(n=>n.tagName.toLowerCase()==='svg');
 const icon_width=icons.reduce((sum,n)=>sum+n.getBoundingClientRect().width+gap,0);
 const width=Math.max(0,slot.clientWidth-parseFloat(style.paddingLeft)-parseFloat(style.paddingRight)-icon_width);
 const height=Math.max(0,slot.clientHeight-parseFloat(style.paddingTop)-parseFloat(style.paddingBottom));
 if(!width||!height)return false;
 if(label!==slot)label.style.setProperty('width',Math.floor(width)+'px','important');label.style.maxHeight='none';
 label.style.setProperty('font-size','12px','important');label.style.textWrap=slot.closest('[data-balance]')?.dataset.balance==='false'?'wrap':'balance';
 const fits=()=>label===slot?(slot.scrollWidth<=slot.clientWidth+1&&slot.scrollHeight<=slot.clientHeight+1):(label.scrollWidth<=width+1&&label.scrollHeight<=height+1);
 if(!fits()){slot.dataset.rfFit='needs-space';return false;}
 let low=12,high=max;for(let i=0;i<7;i++){const mid=(low+high)/2;label.style.setProperty('font-size',mid+'px','important');if(fits())low=mid;else high=mid;}
 label.style.setProperty('font-size',Math.floor(low*10)/10+'px','important');slot.dataset.rfFit='fit';slot.dataset.fitOverflow='false';return true;
}
function visible(button){return button.isConnected&&!button.closest('[hidden]')&&button.getClientRects().length>0&&getComputedStyle(button).visibility!=='hidden';}
function sync_focus(demo){
 const selected=demo.buttons[demo.state.focus];demo.buttons=demo._rf_all_buttons.filter(b=>visible(b)&&!b.disabled);
 demo.state.focus=Math.max(0,selected?demo.buttons.indexOf(selected):0);demo.highlight();
}
function page_button(demo,label,action,parent,cls=''){const b=demo.button(label,action,parent,cls);demo._rf_all_buttons.push(b);return b;}
function paginate_list(demo){
 const body=demo.body;if(!body.classList.contains('av-list'))return;
 const entries=[...body.children];if(!entries.length)return;
 body.classList.add('rf-paged');const content=element('div','rf-list-content');content.append(...entries);body.append(content);
 const key=[demo.state.screen,demo.state.screen==='config-section'?demo.state.section||'':'',demo.state.family||'',demo.state.rf_detail?.title||''].join('|');
 const saved=demo.state.rf_pages||(demo.state.rf_pages={});
 const bar=element('div','rf-pages');body.append(bar);let page=saved[key]||0,pages=[],last_height=-1;
 const previous=page_button(demo,'Previous page',()=>show(page-1),bar);const count=element('span');count.setAttribute('aria-live','polite');bar.append(count);
 const next=page_button(demo,'Next page',()=>show(page+1),bar);
 function show(value){page=Math.max(0,Math.min(value,pages.length-1));saved[key]=page;entries.forEach(e=>e.hidden=true);for(const e of pages[page]||[])e.hidden=false;
  previous.disabled=page===0;next.disabled=page>=pages.length-1;count.textContent=(page+1)+' / '+pages.length;
  sync_focus(demo);fit_device(demo);}
 function layout(){
  const height=body.clientHeight;if(height<1||height===last_height)return;last_height=height;
  const rich=entries.some(e=>e.matches('.av-rich,.av-setting-row,.rf-rich-row,.rf-detail-entry'));
  const minimum=rich?48:32;const need=entries.length*(minimum+4)-4>height;
  bar.hidden=!need;const available=height-(need?32:0);const capacity=Math.max(1,Math.floor((available+4)/(minimum+4)));
  const row_height=Math.max(24,Math.min(rich?68:70,(available-(Math.min(capacity,entries.length)-1)*4)/Math.min(capacity,entries.length)));
  pages=[];for(let i=0;i<entries.length;i+=capacity)pages.push(entries.slice(i,i+capacity));
  entries.forEach(e=>e.style.height=row_height+'px');show(page);
 }
 const observer=new ResizeObserver(layout);observer.observe(body);layout();demo._rf_cleanup.push(()=>observer.disconnect());
}
/** A crowded navigation strip pages complete controls; no clipped horizontal scrolling. */
function paginate_nav(demo){
 const nav=demo.nav,entries=[...nav.children].filter(n=>n.tagName==='BUTTON');
 const capacity=Math.max(2,Math.floor((demo.device.clientWidth-78)/70));if(entries.length<=capacity)return;
 const prev=page_button(demo,'Previous controls',()=>show(page-1),nav,'rf-nav-page');prev.querySelector('.av-label').textContent='‹';
 const next=page_button(demo,'Next controls',()=>show(page+1),nav,'rf-nav-page');next.querySelector('.av-label').textContent='›';
 nav.prepend(prev);let page=0;const pages=Math.ceil(entries.length/capacity);
 function show(value){page=Math.max(0,Math.min(value,pages-1));entries.forEach((e,i)=>e.hidden=i<page*capacity||i>=(page+1)*capacity);prev.disabled=page===0;next.disabled=page===pages-1;sync_focus(demo);fit_device(demo);}
 show(0);
}
/** Full source descriptions have a separate paged reading surface, never a clipped line. */
function details(demo){
 const value=demo.state.rf_detail;
 if(value){
  demo.title.textContent='Details';demo.output.textContent=value.title;demo.nav.replaceChildren();demo.actions.replaceChildren();demo.buttons=[];
  demo.body.replaceChildren();demo.body.className='av-body av-list';
  const words=value.text.match(/.{1,66}(?:\s|$)|.{1,66}/g)||[value.text];
  for(const line of words)demo.body.append(element('p','rf-detail-entry',line.trim()));
  demo.button('Back',()=>{demo.state.rf_detail=null;demo.render();},demo.actions);return;
 }
 for(const b of [...demo.body.querySelectorAll('.av-rich')]){
  const secondary=b.querySelector('small'),primary=b.querySelector('strong')?.textContent||b.getAttribute('aria-label');
  if(!secondary||secondary.textContent.length<=72)continue;
  const full=secondary.textContent;secondary.textContent=full.slice(0,56).replace(/\s+\S*$/,'')+'…';
  const row=element('div','rf-rich-row');b.before(row);row.append(b);
  const info=demo.button('Details about '+primary,()=>{demo.state.rf_detail={title:primary,text:full};demo.render();},row,'rf-info-button');
  info.querySelector('.av-label').textContent='i';
 }
}
function fit_device(demo){
 if(!demo.device.clientHeight)return;
 for(const slot of [demo.title,demo.output,demo.help]){
  if(slot.querySelector('.rf-fulltext'))continue;
  if(fit_text(slot,slot===demo.output?18:slot===demo.title?16:12))continue;
  // At the readable font floor, offer complete paged text instead of clipping it.
  const text=slot.textContent;if(!text)continue;
  slot.replaceChildren();const b=demo.button(slot===demo.help?'Read guidance':'Read full text',()=>{demo.state.rf_detail={title:slot===demo.output?'Full draft':'Guidance',text};demo.render();},slot,'rf-fulltext');
  demo._rf_all_buttons.push(b);slot.dataset.rfFit='disclosed';sync_focus(demo);
 }
 for(const slot of demo.body.querySelectorAll('.rp-info-line,.rp-empty,.rf-detail-entry'))fit_text(slot,14);
 for(const b of demo.device.querySelectorAll('button')){
  if(!visible(b))continue;
  if(b.classList.contains('rf-setting-button')){
   const css=getComputedStyle(b),height=b.clientHeight-parseFloat(css.paddingTop)-parseFloat(css.paddingBottom)-(b.querySelector('.rf-setting-readonly')?14:0);
   for(const text of b.querySelectorAll('.rf-setting-name,.rf-setting-value')){text.style.height=Math.max(0,height)+'px';fit_text(text,14);}
   continue;
  }
  const fill=demo.root.querySelector('.av-fill')?.checked;
  fit_text(b,b.closest('.av-nav,.av-actions,.rf-pages')?14:fill?36:16);
 }
}
const old_render=Demo.prototype.render;
Demo.prototype.render=function(){
 if(this.root.dataset.refinement!=='true')return old_render.call(this);
 for(const cleanup of this._rf_cleanup||[])cleanup();this._rf_cleanup=[];
 old_render.call(this);details(this);this._rf_all_buttons=[...this.buttons];
 paginate_list(this);paginate_nav(this);
 const observer=new ResizeObserver(()=>fit_device(this));observer.observe(this.device);this._rf_cleanup.push(()=>observer.disconnect());
 // Historical fitter runs in its own animation frame. Fit the new chapter last.
 let frame=requestAnimationFrame(()=>{frame=requestAnimationFrame(()=>fit_device(this));});this._rf_cleanup.push(()=>cancelAnimationFrame(frame));
};
window.RefinementFit=Object.freeze({fit_text,fit_device,paginate_list});
})();
