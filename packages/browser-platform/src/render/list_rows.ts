// External
import type { RenderNode } from '@smoothie-control/contracts';

/** Shared file marks are independent of selection and viewport. */
function file_mark(path:string):string {
 const svg = `<svg xmlns="http://www.w3.org/2000/svg" width="20" height="20" viewBox="0 0 20 20" fill="none" stroke="#548fc7" stroke-width="1.8" stroke-linejoin="round"><path d="${path}"/></svg>`;
 return 'url("data:image/svg+xml,' + encodeURIComponent(svg) + '")';
}
const folder_mark=file_mark("M2 5H8L10 7H18V16H2Z");
const program_mark=file_mark("M4 2H12L16 6V18H4Z M7 10H13 M7 13H12");

type Item = NonNullable<RenderNode['list_items']>[number];
interface ListPaint {
 readonly element: HTMLElement;
 readonly node: RenderNode;
 readonly previous?: RenderNode;
}

/** Create a row once. Its key and role stay stable across reorders. */
function create_row(element: HTMLElement, item: Item, prefix: string): HTMLElement {
 const row=element.ownerDocument.createElement('div');
 row.setAttribute('role','option');
 Object.assign(row.style,{whiteSpace:'nowrap',textOverflow:'ellipsis',overflow:'hidden',boxSizing:'border-box',padding:'0 8px'});
 row.dataset.itemKey=item.key;
 row.id=prefix+encodeURIComponent(item.key);
 return row;
}

/** Reconcile only on a change of keys. Remove retired rows before moving
 * survivors so scrolling a window forward keeps its overlap attached. */
function reconcile_rows(element: HTMLElement, items: readonly Item[], prefix: string): void {
 const incoming=new Set(items.map(item=>item.key));
 const retained=new Map<string,HTMLElement>();
 for(const child of Array.from(element.children) as HTMLElement[]){
  const key=child.dataset.itemKey;
  if(key===undefined||!incoming.has(key)||retained.has(key))child.remove();
  else retained.set(key,child);
 }
 for(const [index,item] of items.entries()){
  const row=retained.get(item.key)??create_row(element,item,prefix);
  retained.delete(item.key);
  const position=element.children.item(index);
  if(position!==row)element.insertBefore(row,position);
 }
}

/** Share the engine's list window among its rows. The window clips each
 * row without changing its height. An offset-only change needs no row work. */
export function paint_list({element,node,previous}: ListPaint): void {
 const items=node.list_items??[];
 const before=previous?.list_items;
 const action=node.id==='file_more'||node.id==='file_select'||node.id==='file_play';
 const file=action||node.id==='file_size'||node.id==='controller_files'||node.id==='local_programs_entries'||node.id==='mounted_programs_entries';
 const border=node.style.border_width??0;
 const count=Math.max(1,items.length);
 const row_height=file?node.bounds.height/count:Math.min(56,Math.floor((node.bounds.height-2*border)/count));
 const same_keys=element.childElementCount===items.length&&before?.length===items.length&&
  items.every((item,i)=>before[i]?.key===item.key);
 const same_geometry=same_keys&&previous?.bounds.height===node.bounds.height&&
  previous.bounds.width===node.bounds.width&&(previous.style.border_width??0)===border;
 const same_enabled=!action||previous?.interaction.enabled===node.interaction.enabled;
 if(!same_keys)reconcile_rows(element,items,'runtime-option-'+encodeURIComponent(node.id)+'-');
 if(!same_keys||previous?.selected_key!==node.selected_key){
  const at=node.selected_key===undefined?-1:items.findIndex(item=>item.key===node.selected_key);
  const active=at<0?undefined:element.children.item(at);
  if(active)element.setAttribute('aria-activedescendant',active.id);
  else element.removeAttribute('aria-activedescendant');
 }
 for(let index=0;index<items.length;index++){
  const item=items[index]!;
  const selected=node.selected_key===item.key;
  const selection_changed=!same_keys||selected!==(previous?.selected_key===item.key);
  const content_changed=!same_geometry||!same_enabled||item.text!==before?.[index]?.text;
  if(!selection_changed&&!content_changed)continue;
  const row=element.children.item(index) as HTMLElement;
  if(selection_changed){
   row.setAttribute('aria-selected',String(selected));
   if(file)row.style.backgroundColor=selected?'color-mix(in srgb, currentColor 16%, transparent)':index%2?'color-mix(in srgb, currentColor 5%, transparent)':'transparent';
  }
  if(!content_changed)continue;
  if(!same_geometry){
   row.style.lineHeight=row_height>=20?row_height+'px':'';
   if(file){
    row.style.marginTop=index===0&&border>0?-border+'px':'';
    row.style.height=row_height+'px';
    row.style.textAlign=action?'center':node.id==='file_size'?'end':'start';
    row.style.textTransform='none';
    row.style.padding=action?'0':'0 10px';
    row.style.boxShadow='inset 0 -1px color-mix(in srgb, currentColor 16%, transparent)';
    if(action)row.style.fontSize='24px';
   }
  }
  let text=item.text;
  if(file){
   const unavailable=action&&(!node.interaction.enabled||item.text==='—');
   const operation=node.id==='file_more'?'More file actions':node.id==='file_play'?'Review for playback':item.text==='●'?'Current file':'Select';
   const title=action?(unavailable?'Unavailable':operation)+' · '+item.key:item.key;
   row.title=title;
   row.setAttribute('aria-label',title);
   row.setAttribute('aria-disabled',String(unavailable));
   row.style.cursor=unavailable?'default':'pointer';
   row.style.opacity=unavailable?'0.48':'1';
   if(!action&&node.id!=='file_size'){
    row.style.whiteSpace='pre';
    const folder=node.id==='controller_files'&&item.text.startsWith('›  ')&&item.text.endsWith('/');
    const mark=node.bounds.width>=210&&item.text!=='‹  Up';
    row.style.backgroundImage=mark?(folder?folder_mark:program_mark):'none';
    row.style.backgroundRepeat='no-repeat';
    row.style.backgroundPosition='8px center';
    row.style.paddingInlineStart=mark?'36px':'6px';
    if(mark&&folder)text=item.text.slice(3);
   }
  }else if(row.title!==item.text)row.title=item.text;
  if(row.textContent!==text)row.textContent=text;
 }
}
