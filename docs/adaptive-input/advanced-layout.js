/* Two-list layout: persistent actions are reserved; More consumes one genuine slot. */
(() => {
'use strict';
const finite=value=>Math.max(0,Number.isFinite(Number(value))?Number(value):0);
const gcd=(a,b)=>b?gcd(b,a%b):a;
function plan_layout({width,height,count,persistent_count=0,min_target=36,gap=6}){
 width=finite(width);height=finite(height);count=Math.floor(finite(count));persistent_count=Math.floor(finite(persistent_count));gap=finite(gap);
 const preferred=Math.max(36,finite(min_target)||36);
 let target=preferred,compact=false;
 let persistent_columns,persistent_rows,persistent_height,available_height,max_columns,max_rows;
 const allocate=()=>{
  persistent_columns=Math.max(1,Math.floor((width+gap)/(target+gap)));
  persistent_rows=Math.ceil(persistent_count/persistent_columns);
  persistent_height=persistent_rows?persistent_rows*target+(persistent_rows-1)*gap:0;
  available_height=Math.max(0,height-persistent_height-(persistent_count&&count?gap:0));
  max_columns=Math.max(0,Math.floor((width+gap)/(target+gap)));
  max_rows=Math.max(0,Math.floor((available_height+gap)/(target+gap)));
 };
 allocate();
 // Retry compact geometry after reserving persistent actions, not before.
 if(width>=24&&height>=24&&((count>0&&max_columns*max_rows===0)||(persistent_count>0&&(width<target||persistent_height>height)))){target=24;compact=true;allocate();}
 const capacity=max_columns*max_rows;
 const impossible=(persistent_count>0&&(width<target||persistent_height>height))||(count>0&&capacity===0);
 const overflow=count>capacity;
 const visible_count=overflow?Math.max(0,capacity-1):count;
 const slots=visible_count+(overflow&&capacity>0?1:0);
 const base={width,height,available_height,target,compact,persistent_count,persistent_columns,persistent_rows,persistent_height,capacity,visible_count,slots,overflow,impossible,scroll_required:impossible,fallback:impossible?'scroll-with-explicit-warning':null};
 if(!slots)return {...base,columns:0,rows:0,row_counts:[],grid_columns:0,placements:[]};
 let best;
 for(let rows=1;rows<=Math.min(max_rows,slots);rows++){
  const maximum=Math.ceil(slots/rows);if(maximum>max_columns)continue;
  const minimum=Math.floor(slots/rows),extra=slots%rows;
  const row_counts=Array.from({length:rows},(_,index)=>minimum+(index<extra?1:0));
  const cell_height=(available_height-gap*(rows-1))/rows;
  const score=row_counts.reduce((sum,n)=>sum+Math.abs(Math.log(((width-gap*(n-1))/n)/cell_height/1.35)),0)/rows;
  if(!best||score<best.score)best={rows,columns:maximum,row_counts,score};
 }
 const grid_columns=best.row_counts.reduce((multiple,n)=>multiple*n/gcd(multiple,n),1);
 const placements=best.row_counts.flatMap((n,row)=>Array.from({length:n},(_,column)=>({row:row+1,column:column*grid_columns/n+1,span:grid_columns/n,width:(width-gap*(n-1))/n,height:(available_height-gap*(best.rows-1))/best.rows})));
 return {...base,...best,grid_columns,placements};
}
const {Demo}=window.AdvancedInput;
const original_render=Demo.prototype.render;
Demo.prototype.render=function(...args){this._layout_cleanup?.();this._layout_cleanup=null;return original_render.apply(this,args);};
function measure_inner(node){const bounds=node.getBoundingClientRect(),style=getComputedStyle(node);return {width:Math.max(0,bounds.width-parseFloat(style.paddingLeft||0)-parseFloat(style.paddingRight||0)-parseFloat(style.borderLeftWidth||0)-parseFloat(style.borderRightWidth||0)),height:Math.max(0,bounds.height-parseFloat(style.paddingTop||0)-parseFloat(style.paddingBottom||0)-parseFloat(style.borderTopWidth||0)-parseFloat(style.borderBottomWidth||0))};}
Demo.prototype.presets=function(){
 const count=Number(this.root.querySelector('.av-count')?.value||4),extras=[.01,.1,.5,2,3,4,20,25,50,75,125,150,200,250,500,750,1000,1500,2000,5000],values=count===4?[1,5,10,100]:Array.from({length:count},(_,index)=>index<4?[1,5,10,100][index]:extras[index-4]);
 this.title.textContent=this.state.editor_title||'Number · useful space';this.output.textContent=this.state.draft||'Choose a value';
 this.button('Custom',()=>this.go('keypad'),this.actions).dataset.layoutId='custom';this.button('Cancel',()=>{this.state.layout_overflow=false;this.cancel();},this.actions).dataset.layoutId='cancel';
 if(this.state.layout_overflow)this.button('Close more',()=>{this.state.layout_overflow=false;this.state.layout_focus_id='more';this.state.focus=0;this.render();},this.actions).dataset.layoutId='close-more';
 this.body.classList.add('av-layout-grid');this.body.style.height='auto';
 const body=this.body;let frame=0,observer=null,last_geometry='';
 const cleanup=()=>{if(frame)cancelAnimationFrame(frame);frame=0;observer?.disconnect();};
 this._layout_cleanup=cleanup;
 // Geometry-only updates never call render. Identical dimensions do no work.
 const update=()=>{
  frame=0;if(this.body!==body||!body.isConnected){cleanup();return;}
  const bounds=measure_inner(body),geometry=bounds.width.toFixed(3)+':'+bounds.height.toFixed(3);
  if(geometry===last_geometry)return;last_geometry=geometry;
  const focused=this.state.layout_focus_id||this.buttons[this.state.focus]?.dataset.layoutId;delete this.state.layout_focus_id;
  this.buttons=this.buttons.filter(button=>!body.contains(button));body.replaceChildren();
  const plan=plan_layout({...bounds,count:values.length,min_target:36,gap:6});
  body.dataset.compact=String(plan.compact);body.dataset.geometry=plan.impossible?'fallback':'fits';body.dataset.capacity=String(plan.capacity);body.dataset.totalCount=String(values.length);this.state.layout_plan=plan;
  const add=value=>{const button=this.button(String(value),()=>{this.state.draft=String(value);this.state.layout_overflow=false;this.go('review');},body);button.dataset.layoutId='preset:'+value;return button;};
  if(this.state.layout_overflow){
   body.style.display='grid';body.style.gridTemplateColumns='repeat(auto-fit,minmax(36px,1fr))';body.style.gridTemplateRows='none';body.style.gridAutoRows='minmax(36px,1fr)';body.style.overflow='auto';
   for(const value of values)add(value);body.dataset.visibleCount='0';body.dataset.scrollableCount=String(values.length);body.dataset.overflowView='true';
  }else{
   body.dataset.overflowView='false';body.dataset.scrollableCount='0';body.style.display='grid';body.style.gap='6px';body.style.gridAutoRows='';body.style.gridTemplateColumns=plan.grid_columns?'repeat('+plan.grid_columns+',minmax(0,1fr))':'minmax(24px,1fr)';body.style.gridTemplateRows=plan.rows?'repeat('+plan.rows+',minmax(0,1fr))':'minmax(24px,1fr)';
   const direct=plan.impossible?0:plan.visible_count;
   for(const value of values.slice(0,direct))add(value);
   if(plan.overflow){const more=this.button('More',()=>{this.state.layout_overflow=true;this.state.layout_focus_id='preset:'+values[0];this.state.focus=0;this.render();},body);more.dataset.layoutId='more';more.title='Open all '+values.length+' presets; Close more returns';more.setAttribute('aria-label','More presets');}
   Array.from(body.children).forEach((button,index)=>{const slot=plan.placements[index];button.style.minWidth=plan.target+'px';button.style.minHeight=plan.target+'px';if(slot){button.style.gridColumn=slot.column+' / span '+slot.span;button.style.gridRow=String(slot.row);}});
   body.dataset.visibleCount=String(direct);
  }
  if(!plan.impossible){this.help.style.display='';body.removeAttribute('aria-label');}
  if(plan.impossible){this.help.hidden=false;this.help.style.display='block';this.help.textContent='Available area is too small: scroll fallback; persistent controls remain available.';body.setAttribute('aria-label','Presets; insufficient area, scroll fallback');}
  const match=this.buttons.findIndex(button=>button.dataset.layoutId===focused);this.state.focus=match>=0?match:Math.min(this.state.focus,this.buttons.length-1);this.highlight();
  // Parent listeners apply icons/text fitting to the newly inserted buttons.
  this.root.dispatchEvent(new CustomEvent('av-layout-ready',{bubbles:true,detail:{plan}}));
 };
 const schedule=()=>{if(!frame)frame=requestAnimationFrame(update);};
 if(typeof ResizeObserver!=='undefined'){observer=new ResizeObserver(schedule);observer.observe(body);}
 schedule();
};
window.AdvancedLayout={plan_layout,measure_inner};
})();
