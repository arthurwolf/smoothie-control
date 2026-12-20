import type { BoxShadow, Rect, RenderFrame, Result, ScError, ThemeTokens } from '@smoothie-control/contracts';
import { success, failure, boundary_error } from '../result';
import { NodeReconciler, type NodeResource } from './node_reconciler';
import { apply_accessibility, sync_focus } from './accessibility_bridge';
import { draw_primitives } from './canvas_primitives';
import type { AssetCache, DecodedAsset } from './asset_cache';
import type { TextLayoutPort, TextLayoutOptions } from './text_layout';
import { font_family, letter_spacing_of, type TextFont } from './text_measurement';
interface CanvasImages {
 key:string;
 images:Map<string,DecodedAsset>;
 releases:(()=>void)[];
 queued:boolean;
 paint:()=>void;
}
const WRAPPING_KINDS=new Set<string>(['text','button','value','toggle']);
export const KEY_HINT_PREFIX='~hint.';
/** Native focus must never scroll the scene: only core owns scroll offsets.
 * Paint exactly core geometry; no browser layout, binding or navigation interpretation. */
export class SceneRenderer {
 private reconciler:NodeReconciler;private frame?:RenderFrame;private visible=true;private disposed=false;
 private surface_key='';
 private paint_key='';
 private hinted_elements=new Map<HTMLElement,string>();
 private readonly canvas_images=new WeakMap<NodeResource,CanvasImages>();
 constructor(private readonly surface:HTMLElement,private readonly assets:AssetCache,private theme:ThemeTokens,private readonly report:(error:ScError)=>void,private readonly max_nodes=1024,private readonly max_draw=4096,private readonly max_canvas_pixels=16*1024*1024,private readonly text_layout?:TextLayoutPort){this.reconciler=new NodeReconciler(surface.ownerDocument,error=>this.report(boundary_error(error,'Release scene node')));surface.tabIndex=0;surface.setAttribute('aria-label','Interface content');surface.style.position='relative';surface.style.overflow='clip';}
 set_theme(theme:ThemeTokens):void{this.theme=theme;if(this.frame)this.paint(this.frame);}
 set_visible(visible:boolean):void{this.visible=visible;if(visible&&this.frame)this.render(this.frame);}
 render(frame:RenderFrame):Result<void>{
  if(this.disposed)return failure('disposed','Scene renderer is closed.',false);
  if(this.frame&&frame.revision<this.frame.revision)return success(undefined);
  if(frame.nodes.length>this.max_nodes||frame.nodes.some(node=>[node.bounds.x,node.bounds.y,node.bounds.width,node.bounds.height,node.clip.x,node.clip.y,node.clip.width,node.clip.height].some(value=>!Number.isFinite(value))))return failure('render_limit','Scene geometry or node limit is invalid.',false);
  const scale=this.canvas_ratio(frame);const canvas_pixels=frame.nodes.filter(node=>node.kind==='canvas'||node.kind==='svg').reduce((total,node)=>total+Math.ceil(node.bounds.width*scale)*Math.ceil(node.bounds.height*scale),0);if(!Number.isFinite(canvas_pixels)||canvas_pixels>this.max_canvas_pixels||!Number.isFinite(frame.viewport.width)||!Number.isFinite(frame.viewport.height)||frame.viewport.width<0||frame.viewport.height<0||frame.nodes.some(node=>node.bounds.width<0||node.bounds.height<0))return failure('canvas_memory_limit','Scene backing dimensions exceed host bounds.',false);
  if(frame.theme_tokens)this.theme=frame.theme_tokens;this.frame=frame;if(this.visible)this.paint(frame,scale);return success(undefined);
 }
 private paint(frame:RenderFrame,ratio=this.canvas_ratio(frame)):void{
  const surface=this.surface;
  const theme_key=JSON.stringify(this.theme);
  const surface_key=JSON.stringify([frame.viewport.width,frame.viewport.height,frame.viewport.shape,frame.focus_color,theme_key]);
  if(surface_key!==this.surface_key){
   surface.dataset.shape=frame.viewport.shape;surface.style.setProperty('--runtime-focus',frame.focus_color??this.theme.focus.color);surface.style.setProperty('--runtime-focus-width',`${this.theme.focus.width}px`);surface.style.backgroundColor=this.theme.colors.background??'transparent';surface.style.backgroundImage=backdrop_css(this.theme.backdrop,this.theme.colors,frame.viewport.width,frame.viewport.height);surface.style.width=`${frame.viewport.width}px`;surface.style.height=`${frame.viewport.height}px`;surface.style.clipPath=frame.viewport.shape==='round'?`circle(${Math.min(frame.viewport.width,frame.viewport.height)/2}px at 50% 50%)`:'none';
   this.surface_key=surface_key;
  }
  const paint_key=JSON.stringify([theme_key,this.text_layout?.layout_generation]);
  const repaint=paint_key!==this.paint_key;
  const had_focus=surface.contains(surface.ownerDocument.activeElement);
  this.reconciler.reconcile(frame.nodes,surface);
  for(const [element,id] of this.hinted_elements){
   if(frame.nodes.some(n=>n.id===id&&n.decoration&&n.kind==='canvas'))continue;
   element.style.backgroundImage='';
   const owner=this.reconciler.nodes.get(id.slice(KEY_HINT_PREFIX.length));
   if(owner)owner.signature=undefined;
  }
  this.hinted_elements.clear();
  for(const node of frame.nodes){
   const resource=this.reconciler.nodes.get(node.id);if(!resource)continue;
   const canvas=node.kind==='canvas'||node.kind==='svg';
   const scope=node.asset?.interface_id??(canvas?this.interface_id:undefined);
   const asset_version=scope?this.assets.generation?.(scope):undefined;
   // Semantics, focus and editing can change without geometric damage.
   // Focus is painted by CSS from the accessibility bridge. Avoid
   // rebuilding a button's caption, icon and background on focus alone.
   const signature=JSON.stringify([node.kind==='button'
    ? {...node,interaction:{...node.interaction,focused:false}}
    : node,canvas?ratio:0,scope,asset_version]);
   const focus_changed=resource.current?.interaction.focused!==node.interaction.focused;
   resource.current=node;
   if(!repaint&&resource.signature===signature&&node.kind!=='text_input'&&node.kind!=='number_input'){
    if(focus_changed)apply_accessibility(resource.element,node);
    continue;
   }
   resource.signature=signature;
   const element=resource.element;element.dataset.kind=node.kind;element.dataset.textRole=node.style.text_role??'body';const {bounds,clip,style}=node;
   Object.assign(element.style,{position:'absolute',left:`${bounds.x}px`,top:`${bounds.y}px`,width:`${Math.max(0,bounds.width)}px`,height:`${Math.max(0,bounds.height)}px`,boxSizing:'border-box',overflow:'hidden',margin:'0',whiteSpace:'pre-wrap',overflowWrap:'anywhere',color:style.foreground??this.theme.colors.foreground??'inherit',backgroundColor:style.background??'transparent',borderColor:style.border_color??'transparent',borderWidth:`${style.border_width??0}px`,borderStyle:'solid',borderRadius:`${style.radius??0}px`,opacity:String(style.opacity??1),textAlign:'',padding:'',clipPath:node_clip_path(node)});
   element.style.boxShadow=[drop_shadow(style.shadows),edge_shadow(style.edges)].filter(Boolean).join(',');
   const token_style=this.theme.text[style.text_role??'body']??{size:16,weight:400,line_height:1.4};const text_style=node.font_size?{...token_style,size:node.font_size}:token_style;element.style.font=`${text_style.weight} ${text_style.size}px/${text_style.line_height} ${font_family(text_style)}`;
    element.style.letterSpacing=letter_spacing_of(text_style);element.style.textTransform=text_style.uppercase?'uppercase':'';
    element.style.textShadow=text_shadow(style.text_shadows);element.style.backdropFilter=style.backdrop_blur?`blur(${style.backdrop_blur}px) saturate(1.5)`:'';element.style.backgroundImage='';
   apply_accessibility(element,node);
   const rotated_button=node.kind==="button"&&Boolean(node.text_rotation);
   const stacked=node.icon_stack||rotated_button;
   Object.assign(element.style,{display:stacked?"flex":"",flexDirection:stacked?"column":"",justifyContent:stacked?"center":"",alignItems:stacked?"center":"",gap:stacked?"4px":""});
   // Reserved key-hint gutter (controls-and-indicators-v0.1 section 2.1): text and icon stay left of it; the background stays full size.
   if(node.content_inset_right)element.style.paddingRight=`${node.content_inset_right}px`;
   if(node.kind==='text_input'||node.kind==='number_input'){const input=element as HTMLInputElement;if(input!==surface.ownerDocument.activeElement)input.value=node.interaction.unknown?'':node.text??String(node.value??'');input.placeholder=node.placeholder??'';input.title=node.interaction.error_reason??'';input.style.outline=node.interaction.error_reason?`2px solid ${this.theme.colors.error??'currentColor'}`:'';if(node.max_length!==undefined)input.maxLength=node.max_length;else input.removeAttribute('maxlength');for(const name of ['min','max','step'] as const){const value=node[name];if(value===undefined)input.removeAttribute(name);else input.setAttribute(name,String(value));}}
   else if(node.kind==='progress'){const minimum=node.min??0;const maximum=node.max??100;const numeric=!node.interaction.unknown&&typeof node.value==='number'?node.value:minimum;const percent=maximum>minimum?Math.max(0,Math.min(100,(numeric-minimum)/(maximum-minimum)*100)):0;element.textContent='';element.style.background=`linear-gradient(to right, ${this.theme.colors.accent??style.foreground??'currentColor'} ${percent}%, ${this.progress_track(style.background)} ${percent}%)`;}
   else if(node.kind==='list')this.paint_list(element,node);
   else if(!['image','icon','canvas','svg'].includes(node.kind))this.paint_text(element,node,node.interaction.error_reason??(node.interaction.unknown?'Unknown':node.text??(node.value===null||node.value===undefined?'':String(node.value))),text_style);
   // The engine places a control's caption and icon; the element's padding reproduces its label box.
   if(node.label_box){const edge=style.border_width??0,box=node.label_box;
    Object.assign(element.style,{padding:`${Math.max(0,box.y-bounds.y-edge)}px ${Math.max(0,bounds.x+bounds.width-box.x-box.width-edge)}px ${Math.max(0,bounds.y+bounds.height-box.y-box.height-edge)}px ${Math.max(0,box.x-bounds.x-edge)}px`});
    if(node.icon_box)element.style.textAlign='start';}
   // Monochrome icons consume only a validated raster's alpha channel. The
   // same cached bytes can follow foreground/theme changes without reloading.
   if(node.kind==='icon'&&node.asset)element.style.backgroundColor=style.foreground??this.theme.colors.foreground??'currentColor';
   if(node.asset){const asset_key=node.asset.interface_id+'\0'+node.asset.path+'\0'+asset_version;if(resource.asset_key!==asset_key){resource.generation++;resource.release_assets();resource.image?.remove();resource.image=undefined;element.style.maskImage=node.kind==='icon'?'linear-gradient(transparent,transparent)':'';resource.asset_key=asset_key;const generation=resource.generation;
    void this.assets.acquire(node.asset).then(result=>{
     if(!result.ok){if(!this.disposed&&generation===resource.generation){resource.asset_key=undefined;resource.signature=undefined;this.report(result.error);}return;}
     if(this.disposed||generation!==resource.generation){result.value.release();return;}
     resource.release_assets=result.value.release;
     const mask=`url("${result.value.asset.url}")`;
     if(node.kind==='icon'){element.style.maskImage=mask;element.style.maskSize='contain';element.style.maskPosition='center';element.style.maskRepeat='no-repeat';return;}
     if(node.kind==='button'||node.kind==='toggle'){
      const icon=surface.ownerDocument.createElement('span');icon.className='runtime-button-image';icon.setAttribute('aria-hidden','true');
      Object.assign(icon.style,{display:'inline-block',width:'1.15em',height:'1.15em',verticalAlign:'-.18em',marginRight:node.icon_stack?'0':'.5em',backgroundColor:'currentColor',maskImage:mask,maskSize:'contain',maskPosition:'center',maskRepeat:'no-repeat',pointerEvents:'none'});
      this.style_button_icon(icon,resource.current??node);
      element.prepend(icon);resource.image=icon;return;
     }
     const image=element.tagName==='IMG'?element as HTMLImageElement:surface.ownerDocument.createElement('img');image.src=result.value.asset.url;image.alt=element.tagName==='IMG'?(resource.current??node).a11y.label:'';
     if(!(element.tagName==='IMG')){image.className='runtime-button-image';element.prepend(image);resource.image=image;}
    }).catch(()=>{
     if(resource.generation!==generation||this.disposed)return;
     resource.asset_key=undefined;resource.signature=undefined;
     this.report({code:'image_failure',message:'Package image could not be displayed.',retryable:true});
    });
   }else if(resource.image&&!resource.image.isConnected)element.prepend(resource.image);}else if(resource.asset_key){resource.generation++;resource.release_assets();resource.asset_key=undefined;resource.image?.remove();resource.image=undefined;element.style.maskImage='';if(node.kind==='image')element.removeAttribute('src');resource.release_assets=()=>undefined;}
   if(resource.image?.classList.contains('runtime-button-image')&&(node.kind==='button'||node.kind==='toggle')){
    this.style_button_icon(resource.image,node);
   }
   if(node.kind==='image'&&node.asset)(element as HTMLImageElement).alt=node.a11y.label;
   if(style.brackets)paint_brackets(element,style.brackets,style.border_width??0);
   if(node.kind==='canvas'||node.kind==='svg')this.draw_canvas(node,resource,ratio);
  }
  this.paint_key=paint_key;
  for(const node of frame.nodes){
   if(!node.decoration||node.kind!=='canvas'||!node.id.startsWith(KEY_HINT_PREFIX))continue;
   const hint=this.reconciler.nodes.get(node.id)?.element as HTMLCanvasElement|undefined;
   const owner=this.reconciler.nodes.get(node.id.slice(KEY_HINT_PREFIX.length))?.element;
   if(!hint||!owner||!hint.width||!hint.height)continue;
   // A background layer sits over the owner's fill and under its caption, including native input text.
   const resource=this.reconciler.nodes.get(node.id)!;
   resource.hint_url??='url("'+hint.toDataURL()+'")';
   if(owner.style.backgroundImage!==resource.hint_url)owner.style.backgroundImage=resource.hint_url;
   owner.style.backgroundRepeat='no-repeat';
   owner.style.backgroundSize=`${node.bounds.width}px ${node.bounds.height}px`;
   owner.style.backgroundOrigin='border-box';
   owner.style.backgroundPosition=`${node.bounds.x-Number.parseFloat(owner.style.left)}px ${node.bounds.y-Number.parseFloat(owner.style.top)}px`;
   hint.style.visibility='hidden';
   this.hinted_elements.set(owner,node.id);
  }
  sync_focus(surface,frame,this.reconciler.nodes,had_focus);
 }
 /** Keep cached icons aligned when a viewport change reuses the button node. */
 private style_button_icon(icon:HTMLElement,node:RenderFrame['nodes'][number]):void{
  const place=node.icon_box;
  if(place){const edge=node.style.border_width??0;
   Object.assign(icon.style,{position:'absolute',left:`${place.x-node.bounds.x-edge}px`,top:`${place.y-node.bounds.y-edge}px`,width:`${place.width}px`,height:`${place.height}px`,margin:'0'});return;}
  const rotated=node.kind==='button'&&Boolean(node.text_rotation);
  Object.assign(icon.style,{position:'',left:'',top:''});
  const size=rotated?'11px':'1.15em';
  Object.assign(icon.style,{width:size,height:size,marginRight:rotated||node.icon_stack?'0':'.5em',
   flexShrink:rotated?'0':'',order:rotated?(node.text_rotation===-90?'1':'-1'):''});
 }
 /** Share the engine's list window among its rows. Scrolling clips the window,
  * never the height of the rows inside it. */
 private paint_list(element:HTMLElement,node:RenderFrame['nodes'][number]):void{
  const items=node.list_items??[];
  const row_height=Math.min(56,Math.floor((node.bounds.height-2*(node.style.border_width??0))/Math.max(1,items.length)));
  const id_prefix=`runtime-option-${encodeURIComponent(node.id)}-`;
  if(node.selected_key!==undefined)element.setAttribute('aria-activedescendant',id_prefix+encodeURIComponent(node.selected_key));
  else element.removeAttribute('aria-activedescendant');

  // Keep a pointer or assistive-technology target attached while the same window repaints.
  const rows=Array.from(element.children) as HTMLElement[];
  if(rows.length!==items.length||items.some((item,index)=>rows[index]?.dataset.itemKey!==item.key)){
   rows.length=0;
   for(const item of items){
    const row=element.ownerDocument.createElement('div');
    row.setAttribute('role','option');
    Object.assign(row.style,{whiteSpace:'nowrap',textOverflow:'ellipsis',overflow:'hidden',boxSizing:'border-box',padding:'0 8px'});
    row.dataset.itemKey=item.key;
    row.id=id_prefix+encodeURIComponent(item.key);
    rows.push(row);
   }
   element.replaceChildren(...rows);
  }
  for(const [index,item] of items.entries()){
   const row=rows[index]!;
   // Preserve the theme's line height for overfull, legacy fixed-height windows.
   row.style.lineHeight=row_height>=20?row_height+'px':'';
   const selected=String(node.selected_key===item.key);
   if(row.getAttribute('aria-selected')!==selected)row.setAttribute('aria-selected',selected);
   if(row.textContent!==item.text)row.textContent=item.text;
   const action=node.id==='file_more'||node.id==='file_select'||node.id==='file_play';
   const file=action||node.id==='file_size'||node.id==='controller_files'||node.id==='local_programs_entries';
   if(file){
    const unavailable=action&&(!node.interaction.enabled||item.text==='—');
    const operation=node.id==='file_more'?'More file actions':node.id==='file_play'?'Review for playback':item.text==='●'?'Current file':'Select';
    const title=action?(unavailable?'Unavailable':operation)+' · '+item.key:item.key;
    row.title=title;
    row.setAttribute('aria-label',title);
    row.setAttribute('aria-disabled',String(unavailable));
    row.style.cursor=unavailable?'default':'pointer';
    row.style.textAlign=action?'center':node.id==='file_size'?'end':'start';
    row.style.textTransform='none';
    row.style.padding=action?'0':'0 10px';
    row.style.boxShadow='inset 0 -1px color-mix(in srgb, currentColor 16%, transparent)';
    row.style.opacity=unavailable?'0.48':'1';
    row.style.backgroundColor=selected==='true'?'color-mix(in srgb, currentColor 16%, transparent)':index%2?'color-mix(in srgb, currentColor 5%, transparent)':'transparent';
    if(action)row.style.fontSize='24px';
   }else if(row.title!==item.text)row.title=item.text;
  }
 }
 /**
  * Text content of text, button, value and toggle nodes. A node that authored `wrap`, `max_lines`, `overflow` or `text_align`
  * is painted from the lines the measurement port counted (components-v0.1 section 10.13): the browser never re-wraps
  * (`white-space: pre`), `\n` breaks, the last visible line carries the `...`, and alignment applies per line. Other nodes and
  * hosts without a canvas context keep the CSS pre-wrap path. Padding is not in `RenderNode`, so the lines are broken at the
  * node's full width: never more lines than were measured.
  */
 private paint_text(element:HTMLElement,node:RenderFrame['nodes'][number],content:string,font:TextFont):void{
  if(node.kind==='button'&&node.text_rotation){
   const caption=element.querySelector<HTMLElement>('.runtime-caption')??element.ownerDocument.createElement('span');
   caption.className='runtime-caption';
   if(caption.textContent!==content)caption.textContent=content;
   const has_icon=Boolean(node.asset);
   Object.assign(caption.style,{
    writingMode:'vertical-rl',textOrientation:'sideways',
    transform:node.text_rotation===-90?'rotate(180deg)':'none',
    whiteSpace:'nowrap',overflow:'hidden',textOverflow:'ellipsis',
    maxHeight:`${Math.max(0,node.bounds.height-(has_icon?15:0))}px`,
   });
   if(!caption.parentNode)element.replaceChildren(caption);
   return;
  }
  if(node.kind==='text'&&node.text_rotation){
   const caption=element.querySelector<HTMLElement>('.runtime-caption')??element.ownerDocument.createElement('span');
   caption.className='runtime-caption';
   if(caption.textContent!==content)caption.textContent=content;
   Object.assign(caption.style,{
    position:'absolute',left:'50%',top:'50%',width:`${node.bounds.height}px`,
    transform:`translate(-50%, -50%) rotate(${node.text_rotation}deg)`,
    whiteSpace:'nowrap',textAlign:'center',overflow:'hidden',textOverflow:'ellipsis',
   });
   if(!caption.parentNode)element.replaceChildren(caption);
   return;
  }
  const authored=node.text_wrap!==undefined||node.text_max_lines!==undefined||node.text_overflow!==undefined||node.text_align!==undefined;
  const options:TextLayoutOptions={max_width:Math.max(0,node.label_box?.width??node.bounds.width-(node.content_inset_right??0)),...(node.text_wrap!==undefined?{wrap:node.text_wrap}:{}),...(node.text_max_lines!==undefined?{max_lines:node.text_max_lines}:{}),...(node.text_overflow!==undefined?{overflow:node.text_overflow}:{})};
  const laid=authored&&WRAPPING_KINDS.has(node.kind)&&node.bounds.width>0?this.text_layout?.layout(content,font,options):undefined;
  if(!laid){this.update_text(element,content);return;}
  element.style.whiteSpace='pre';element.style.overflowWrap='normal';if(!node.label_box)element.style.padding=`0 ${node.content_inset_right??0}px 0 0`;
  if(node.text_align!==undefined)element.style.textAlign=node.text_align==='center'?'center':node.text_align==='end'?'end':'start';
  this.update_text(element,laid.lines.join('\n'));
 }
 /** Retain the icon and the text node while focus or colours change. */
 private update_text(element:HTMLElement,value:string):void{
  if(element.querySelector('.runtime-caption')){element.replaceChildren(value);return;}
  const text=element.lastChild;
  if(text?.nodeType===3){if(text.nodeValue!==value)text.nodeValue=value;}
  else if(value)element.append(value);
 }
 /** Backing-store pixels per CSS pixel: the host scale times any CSS zoom the display stage applies to the surface, so a zoomed stage stays sharp. */
 private canvas_ratio(frame:RenderFrame):number{
  let zoom=1;const width=Number.parseFloat(this.surface.style.width)||frame.viewport.width;
  if(width>0){const measured=this.surface.getBoundingClientRect().width;if(Number.isFinite(measured)&&measured>0)zoom=measured/width;}
  const ratio=frame.viewport.scale*zoom;return Number.isFinite(ratio)?Math.min(4,Math.max(1,ratio)):1;
 }
 /** Track color of a progress bar: the node background unless it is fully transparent, then the themed raised surface. */
 private progress_track(background:string|undefined):string{
  const clear=background===undefined||background==='transparent'||/^#[0-9a-fA-F]{6}00$/.test(background);
  return clear?this.theme.colors.raised??this.theme.colors.surface??'transparent':background;
 }
 /** A canvas owns its image leases across revisions until its package or paths change. */
 private draw_canvas(node:RenderFrame['nodes'][number],resource:NodeResource,ratio:number):void{
  const canvas=resource.element as HTMLCanvasElement;
  const primitives=node.draw??[];
  const css_width=node.bounds.width,css_height=node.bounds.height;
  const pixel_width=Math.ceil(css_width*ratio),pixel_height=Math.ceil(css_height*ratio);
  if(canvas.width!==pixel_width)canvas.width=pixel_width;
  if(canvas.height!==pixel_height)canvas.height=pixel_height;
  const context=canvas.getContext('2d');
  if(!context){resource.signature=undefined;return;}
  context.setTransform(css_width>0?pixel_width/css_width:ratio,0,0,css_height>0?pixel_height/css_height:ratio,0,0);
  const interface_id=node.asset?.interface_id??this.interface_id;
  const paths=[...new Set(primitives.flatMap(p=>p.kind==='image'?[p.asset]:[]))];
  const key=JSON.stringify([interface_id,interface_id?this.assets.generation?.(interface_id):0,paths]);
  let state=this.canvas_images.get(resource);
  if(!state||state.key!==key){
   resource.release_draw_assets();
   const owned:CanvasImages={key,images:new Map(),releases:[],queued:false,paint:()=>undefined};
   state=owned;
   this.canvas_images.set(resource,owned);
   const generation=++resource.draw_generation;
   resource.release_draw_assets=()=>{
    for(const release of owned.releases)release();
    owned.releases.length=0;owned.images.clear();
   };
   const current=():boolean=>!this.disposed&&resource.draw_generation===generation;
   const failed=(error:ScError):void=>{
    if(!current())return;
    resource.signature=undefined;owned.key='';this.report(error);
   };
   if(interface_id)for(const path of paths){
    void this.assets.acquire({interface_id,path}).then(result=>{
     if(!result.ok){failed(result.error);return;}
     if(!current()){result.value.release();return;}
     owned.releases.push(result.value.release);
     owned.images.set(path,result.value.asset);
     if(owned.queued)return;
     owned.queued=true;
     queueMicrotask(()=>{owned.queued=false;if(current())owned.paint();});
    }).catch(()=>failed({code:'canvas_asset',message:'Canvas image could not be decoded.',retryable:true}));
   }
  }
  const images=state.images;
  state.paint=()=>{
   resource.hint_url=undefined;
   context.clearRect(0,0,css_width,css_height);
   const result=draw_primitives({context,primitives,theme:this.theme,max_primitives:this.max_draw,image:path=>images.get(path)?.image});
   if(!result.ok)this.report(result.error);
  };
  state.paint();
 }
 private interface_id?:string;
 set_interface_id(revision:string):void{this.interface_id=revision;}
 current_frame():RenderFrame|undefined{return this.frame;}
 dispose():void{if(this.disposed)return;this.disposed=true;this.reconciler.dispose();this.hinted_elements.clear();this.frame=undefined;this.surface.removeAttribute('aria-label');}
}

/**
 * Clip path of a node element. Without shadows it is the engine's `clip` (which stops at the node box). With shadows the
 * element also keeps the area the engine allows them (`shadow_clip`, the parent clip intersected with their reach), as a
 * polygon in element coordinates because an inset() cannot reach outside the box. The element's own overflow still keeps
 * text and children inside the box.
 */
export function node_clip_path(node:{readonly bounds:Rect;readonly clip:Rect;readonly shadow_clip?:Rect}):string{
 const {bounds,clip,shadow_clip}=node;
 if(!shadow_clip)return `inset(${Math.max(0,clip.y-bounds.y)}px ${Math.max(0,bounds.x+bounds.width-clip.x-clip.width)}px ${Math.max(0,bounds.y+bounds.height-clip.y-clip.height)}px ${Math.max(0,clip.x-bounds.x)}px)`;
 const left=Math.min(clip.x,shadow_clip.x)-bounds.x,top=Math.min(clip.y,shadow_clip.y)-bounds.y;
 const right=Math.max(clip.x+clip.width,shadow_clip.x+shadow_clip.width)-bounds.x,bottom=Math.max(clip.y+clip.height,shadow_clip.y+shadow_clip.height)-bounds.y;
 return `polygon(${left}px ${top}px, ${right}px ${top}px, ${right}px ${bottom}px, ${left}px ${bottom}px)`;
}

const color_of=(colors:Readonly<Record<string,string>>,value:string):string=>colors[value]??value;
/** Theme `backdrop` as CSS background layers, first on top: grid, discs (last painted on top), then the gradient. */
export function backdrop_css(backdrop:ThemeTokens['backdrop'],colors:ThemeTokens['colors'],width:number,height:number):string{
 if(!backdrop)return '';
 const layers:string[]=[];
 const grid=backdrop.grid;
 if(grid){const line=color_of(colors,grid.color),w=grid.width??1;for(const angle of [90,180])layers.push(`repeating-linear-gradient(${angle}deg, ${line} 0 ${w}px, transparent ${w}px ${grid.size}px)`);}
 for(const disc of [...(backdrop.shapes??[])].reverse()){
  const color=color_of(colors,disc.color),radius=disc.radius*Math.max(width,height);
  layers.push(`radial-gradient(circle ${radius}px at ${disc.x*width}px ${disc.y*height}px, ${color} ${(1-(disc.softness??0))*100}%, transparent 100%)`);
 }
 const stops=backdrop.stops??[];
 if(stops.length>1)layers.push(`linear-gradient(${backdrop.angle??180}deg, ${stops.map(stop=>color_of(colors,stop)).join(', ')})`);
 return layers.join(', ');
}
/** HUD corner marks: two thin bars at the top-left and two at the bottom-right, painted over the box fill. */
function paint_brackets(element:HTMLElement,brackets:{readonly size?:number;readonly width?:number;readonly inset?:number;readonly color:string},border:number):void{
 const size=brackets.size??0,width=brackets.width??1,inset=(brackets.inset??0)+border,bar=`linear-gradient(${brackets.color}, ${brackets.color})`;
 Object.assign(element.style,{backgroundImage:[bar,bar,bar,bar].join(', '),backgroundRepeat:'no-repeat',backgroundOrigin:'border-box',
  backgroundSize:`${size}px ${width}px, ${width}px ${size}px, ${size}px ${width}px, ${width}px ${size}px`,
  backgroundPosition:`left ${inset}px top ${inset}px, left ${inset}px top ${inset}px, right ${inset}px bottom ${inset}px, right ${inset}px bottom ${inset}px`});
}
export function text_shadow(shadows:readonly BoxShadow[]|undefined):string{
 return (shadows??[]).map(shadow=>`${shadow.x??0}px ${shadow.y??0}px ${shadow.blur??0}px ${shadow.color}`).join(',');
}

/** Theme drop shadows (NodeStyle.shadows, first on top) as CSS outer box-shadows; the engine uses the CSS meaning of each field. */
export function drop_shadow(shadows:readonly BoxShadow[]|undefined):string{
 if(!shadows?.length)return '';
 return shadows.map(shadow=>`${shadow.x??0}px ${shadow.y??0}px ${shadow.blur??0}px ${shadow.spread??0}px ${shadow.color}`).join(',');
}

/**
 * Theme bevel rings (NodeStyle.edges, outermost first) as stacked inset shadows: each ring paints its top/left band in
 * `top_left` and its bottom/right band in `bottom_right`. Earlier shadows paint on top, so an inner ring's wider band shows
 * only inside the rings before it.
 */
export function edge_shadow(edges:readonly {readonly top_left:string;readonly bottom_right:string;readonly width?:number}[]|undefined):string{
 if(!edges?.length)return '';
 const layers:string[]=[];let depth=0;
 for(const ring of edges){depth+=ring.width??1;layers.push(`inset ${depth}px ${depth}px 0 0 ${ring.top_left}`,`inset ${-depth}px ${-depth}px 0 0 ${ring.bottom_right}`);}
 return layers.join(',');
}
