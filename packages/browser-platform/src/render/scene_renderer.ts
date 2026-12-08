import type { RenderFrame, Result, ScError, ThemeTokens } from '@smoothie-control/contracts';
import { success, failure, boundary_error } from '../result';
import { NodeReconciler } from './node_reconciler';
import { apply_accessibility, sync_focus } from './accessibility_bridge';
import { draw_primitives } from './canvas_primitives';
import type { AssetCache, DecodedAsset } from './asset_cache';
import type { TextLayoutPort, TextLayoutOptions } from './text_layout';
const WRAPPING_KINDS=new Set<string>(['text','button','value','toggle']);
const KEY_HINT_PREFIX='~hint.';
/** Native focus must never scroll the scene: only core owns scroll offsets.
 * Paint exactly core geometry; no browser layout, binding or navigation interpretation. */
export class SceneRenderer {
 private reconciler:NodeReconciler;private frame?:RenderFrame;private visible=true;private disposed=false;
 private hinted_elements=new Set<HTMLElement>();
 constructor(private readonly surface:HTMLElement,private readonly assets:AssetCache,private theme:ThemeTokens,private readonly report:(error:ScError)=>void,private readonly max_nodes=1024,private readonly max_draw=4096,private readonly max_canvas_pixels=16*1024*1024,private readonly text_layout?:TextLayoutPort){this.reconciler=new NodeReconciler(surface.ownerDocument,error=>this.report(boundary_error(error,'Release scene node')));surface.tabIndex=0;surface.setAttribute('aria-label','Interface content');surface.style.position='relative';surface.style.overflow='clip';}
 set_theme(theme:ThemeTokens):void{this.theme=theme;if(this.frame)this.paint(this.frame);}
 set_visible(visible:boolean):void{this.visible=visible;if(visible&&this.frame)this.paint(this.frame);}
 render(frame:RenderFrame):Result<void>{
  if(this.disposed)return failure('disposed','Scene renderer is closed.',false);
  if(this.frame&&frame.revision<this.frame.revision)return success(undefined);
  if(frame.nodes.length>this.max_nodes||frame.nodes.some(node=>[node.bounds.x,node.bounds.y,node.bounds.width,node.bounds.height,node.clip.x,node.clip.y,node.clip.width,node.clip.height].some(value=>!Number.isFinite(value))))return failure('render_limit','Scene geometry or node limit is invalid.',false);
  const scale=this.canvas_ratio(frame);const canvas_pixels=frame.nodes.filter(node=>node.kind==='canvas'||node.kind==='svg').reduce((total,node)=>total+Math.ceil(node.bounds.width*scale)*Math.ceil(node.bounds.height*scale),0);if(!Number.isFinite(canvas_pixels)||canvas_pixels>this.max_canvas_pixels||!Number.isFinite(frame.viewport.width)||!Number.isFinite(frame.viewport.height)||frame.viewport.width<0||frame.viewport.height<0||frame.nodes.some(node=>node.bounds.width<0||node.bounds.height<0))return failure('canvas_memory_limit','Scene backing dimensions exceed host bounds.',false);
  if(frame.theme_tokens)this.theme=frame.theme_tokens;this.frame=frame;if(this.visible)this.paint(frame);return success(undefined);
 }
 private paint(frame:RenderFrame):void{
  const surface=this.surface;surface.dataset.shape=frame.viewport.shape;surface.style.setProperty('--runtime-focus',frame.focus_color??this.theme.focus.color);surface.style.setProperty('--runtime-focus-width',`${this.theme.focus.width}px`);surface.style.backgroundColor=this.theme.colors.background??'transparent';surface.style.width=`${frame.viewport.width}px`;surface.style.height=`${frame.viewport.height}px`;surface.style.clipPath=frame.viewport.shape==='round'?`circle(${Math.min(frame.viewport.width,frame.viewport.height)/2}px at 50% 50%)`:'none';
  const had_focus=surface.contains(surface.ownerDocument.activeElement);
  this.reconciler.reconcile(frame.nodes,surface);
  for(const element of this.hinted_elements)element.style.backgroundImage='';
  this.hinted_elements.clear();
  for(const node of frame.nodes){const resource=this.reconciler.nodes.get(node.id);if(!resource)continue;const element=resource.element;element.dataset.kind=node.kind;element.dataset.textRole=node.style.text_role??'body';const {bounds,clip,style}=node;
   Object.assign(element.style,{position:'absolute',left:`${bounds.x}px`,top:`${bounds.y}px`,width:`${Math.max(0,bounds.width)}px`,height:`${Math.max(0,bounds.height)}px`,boxSizing:'border-box',overflow:'hidden',margin:'0',whiteSpace:'pre-wrap',overflowWrap:'anywhere',color:style.foreground??this.theme.colors.foreground??'inherit',backgroundColor:style.background??'transparent',borderColor:style.border_color??'transparent',borderWidth:`${style.border_width??0}px`,borderStyle:'solid',borderRadius:`${style.radius??0}px`,opacity:String(style.opacity??1),textAlign:'',padding:'',clipPath:`inset(${Math.max(0,clip.y-bounds.y)}px ${Math.max(0,bounds.x+bounds.width-clip.x-clip.width)}px ${Math.max(0,bounds.y+bounds.height-clip.y-clip.height)}px ${Math.max(0,clip.x-bounds.x)}px)`});
   const text_style=this.theme.text[style.text_role??'body']??{size:16,weight:400,line_height:1.4};element.style.font=`${text_style.weight} ${text_style.size}px/${text_style.line_height} system-ui,sans-serif`;
   apply_accessibility(element,node);
   const rotated_button=node.kind==="button"&&Boolean(node.text_rotation);
   const stacked=node.icon_stack||rotated_button;
   Object.assign(element.style,{display:stacked?"flex":"",flexDirection:stacked?"column":"",justifyContent:stacked?"center":"",alignItems:stacked?"center":"",gap:stacked?"4px":""});
   // Reserved key-hint gutter (controls-and-indicators-v0.1 section 2.1): text and icon stay left of it; the background stays full size.
   if(node.content_inset_right)element.style.paddingRight=`${node.content_inset_right}px`;
   if(node.kind==='text_input'||node.kind==='number_input'){const input=element as HTMLInputElement;if(input!==surface.ownerDocument.activeElement)input.value=node.interaction.unknown?'':node.text??String(node.value??'');input.placeholder=node.placeholder??'';if(node.max_length!==undefined)input.maxLength=node.max_length;else input.removeAttribute('maxlength');for(const name of ['min','max','step'] as const){const value=node[name];if(value===undefined)input.removeAttribute(name);else input.setAttribute(name,String(value));}}
   else if(node.kind==='progress'){const minimum=node.min??0;const maximum=node.max??100;const numeric=!node.interaction.unknown&&typeof node.value==='number'?node.value:minimum;const percent=maximum>minimum?Math.max(0,Math.min(100,(numeric-minimum)/(maximum-minimum)*100)):0;element.textContent='';element.style.background=`linear-gradient(to right, ${this.theme.colors.accent??style.foreground??'currentColor'} ${percent}%, ${this.progress_track(style.background)} ${percent}%)`;}
   else if(node.kind==='list')this.paint_list(element,node);
   else if(!['image','icon','canvas','svg'].includes(node.kind))this.paint_text(element,node,node.interaction.unknown?'Unknown':node.text??(node.value===null||node.value===undefined?'':String(node.value)),text_style);
   // Monochrome icons consume only a validated raster's alpha channel. The
   // same cached bytes can follow foreground/theme changes without reloading.
   if(node.kind==='icon'&&node.asset)element.style.backgroundColor=style.foreground??this.theme.colors.foreground??'currentColor';
   if(node.asset){const asset_key=node.asset.interface_id+'\0'+node.asset.path;if(resource.asset_key!==asset_key){resource.generation++;resource.release_assets();resource.image?.remove();resource.image=undefined;element.style.maskImage=node.kind==='icon'?'linear-gradient(transparent,transparent)':'';resource.asset_key=asset_key;const generation=resource.generation;
    void this.assets.acquire(node.asset).then(result=>{
     if(!result.ok){if(!this.disposed&&generation===resource.generation){resource.asset_key=undefined;this.report(result.error);}return;}
     if(this.disposed||generation!==resource.generation){result.value.release();return;}
     resource.release_assets=result.value.release;
     const mask=`url("${result.value.asset.url}")`;
     if(node.kind==='icon'){element.style.maskImage=mask;element.style.maskSize='contain';element.style.maskPosition='center';element.style.maskRepeat='no-repeat';return;}
     if(node.kind==='button'||node.kind==='toggle'){
      const icon=surface.ownerDocument.createElement('span');icon.className='runtime-button-image';icon.setAttribute('aria-hidden','true');
      Object.assign(icon.style,{display:'inline-block',width:'1.15em',height:'1.15em',verticalAlign:'-.18em',marginRight:node.icon_stack?'0':'.5em',backgroundColor:'currentColor',maskImage:mask,maskSize:'contain',maskPosition:'center',maskRepeat:'no-repeat',pointerEvents:'none'});
      this.style_button_icon(icon,node);
      element.prepend(icon);resource.image=icon;return;
     }
     const image=element instanceof HTMLImageElement?element:surface.ownerDocument.createElement('img');image.src=result.value.asset.url;image.alt=element instanceof HTMLImageElement?node.a11y.label:'';
     if(!(element instanceof HTMLImageElement)){image.className='runtime-button-image';element.prepend(image);resource.image=image;}
    }).catch(()=>this.report({code:'image_failure',message:'Package image could not be displayed.',retryable:true}));
   }else if(resource.image&&!resource.image.isConnected)element.prepend(resource.image);}else if(resource.asset_key){resource.generation++;resource.release_assets();resource.asset_key=undefined;resource.image?.remove();resource.image=undefined;element.style.maskImage='';resource.release_assets=()=>undefined;}
   if(resource.image?.classList.contains('runtime-button-image')&&(node.kind==='button'||node.kind==='toggle')){
    this.style_button_icon(resource.image,node);
   }
   if(node.kind==='canvas'||node.kind==='svg')this.draw_canvas(node,resource.element as HTMLCanvasElement,frame);
  }
  for(const node of frame.nodes){
   if(!node.decoration||node.kind!=='canvas'||!node.id.startsWith(KEY_HINT_PREFIX))continue;
   const hint=this.reconciler.nodes.get(node.id)?.element as HTMLCanvasElement|undefined;
   const owner=this.reconciler.nodes.get(node.id.slice(KEY_HINT_PREFIX.length))?.element;
   if(!hint||!owner||!hint.width||!hint.height)continue;
   // A background layer sits over the owner's fill and under its caption, including native input text.
   owner.style.backgroundImage=`url("${hint.toDataURL()}")`;
   owner.style.backgroundRepeat='no-repeat';
   owner.style.backgroundSize=`${node.bounds.width}px ${node.bounds.height}px`;
   owner.style.backgroundOrigin='border-box';
   owner.style.backgroundPosition=`${node.bounds.x-Number.parseFloat(owner.style.left)}px ${node.bounds.y-Number.parseFloat(owner.style.top)}px`;
   hint.style.visibility='hidden';
   this.hinted_elements.add(owner);
  }
  sync_focus(surface,frame,new Map([...this.reconciler.nodes].map(([id,resource])=>[id,resource.element])),had_focus);
 }
 /** Keep cached icons aligned when a viewport change reuses the button node. */
 private style_button_icon(icon:HTMLElement,node:RenderFrame['nodes'][number]):void{
  const rotated=node.kind==='button'&&Boolean(node.text_rotation);
  const size=rotated?'11px':'1.15em';
  Object.assign(icon.style,{width:size,height:size,marginRight:rotated||node.icon_stack?'0':'.5em',
   flexShrink:rotated?'0':'',order:rotated?(node.text_rotation===-90?'1':'-1'):''});
 }
 private paint_list(element:HTMLElement,node:RenderFrame['nodes'][number]):void{
  const items=node.list_items??[];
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
    row.dataset.itemKey=item.key;
    row.id=id_prefix+encodeURIComponent(item.key);
    rows.push(row);
   }
   element.replaceChildren(...rows);
  }
  for(const [index,item] of items.entries()){
   const row=rows[index]!;
   const selected=String(node.selected_key===item.key);
   if(row.getAttribute('aria-selected')!==selected)row.setAttribute('aria-selected',selected);
   if(row.textContent!==item.text)row.textContent=item.text;
  }
 }
 /**
  * Text content of text, button, value and toggle nodes. A node that authored `wrap`, `max_lines`, `overflow` or `text_align`
  * is painted from the lines the measurement port counted (components-v0.1 section 10.13): the browser never re-wraps
  * (`white-space: pre`), `\n` breaks, the last visible line carries the `...`, and alignment applies per line. Other nodes and
  * hosts without a canvas context keep the CSS pre-wrap path. Padding is not in `RenderNode`, so the lines are broken at the
  * node's full width: never more lines than were measured.
  */
 private paint_text(element:HTMLElement,node:RenderFrame['nodes'][number],content:string,font:{readonly size:number;readonly weight:number}):void{
  if(node.kind==='button'&&node.text_rotation){
   const caption=element.ownerDocument.createElement('span');
   caption.textContent=content;
   const has_icon=Boolean(node.asset);
   Object.assign(caption.style,{
    writingMode:'vertical-rl',textOrientation:'sideways',
    transform:node.text_rotation===-90?'rotate(180deg)':'none',
    whiteSpace:'nowrap',overflow:'hidden',textOverflow:'ellipsis',
    maxHeight:`${Math.max(0,node.bounds.height-(has_icon?15:0))}px`,
   });
   element.replaceChildren(caption);
   return;
  }
  if(node.kind==='text'&&node.text_rotation){
   const caption=element.ownerDocument.createElement('span');
   caption.textContent=content;
   Object.assign(caption.style,{
    position:'absolute',left:'50%',top:'50%',width:`${node.bounds.height}px`,
    transform:`translate(-50%, -50%) rotate(${node.text_rotation}deg)`,
    whiteSpace:'nowrap',textAlign:'center',overflow:'hidden',textOverflow:'ellipsis',
   });
   element.replaceChildren(caption);
   return;
  }
  const authored=node.text_wrap!==undefined||node.text_max_lines!==undefined||node.text_overflow!==undefined||node.text_align!==undefined;
  const options:TextLayoutOptions={max_width:Math.max(0,node.bounds.width-(node.content_inset_right??0)),...(node.text_wrap!==undefined?{wrap:node.text_wrap}:{}),...(node.text_max_lines!==undefined?{max_lines:node.text_max_lines}:{}),...(node.text_overflow!==undefined?{overflow:node.text_overflow}:{})};
  const laid=authored&&WRAPPING_KINDS.has(node.kind)&&node.bounds.width>0?this.text_layout?.layout(content,font,options):undefined;
  if(!laid){element.textContent=content;return;}
  element.style.whiteSpace='pre';element.style.overflowWrap='normal';element.style.padding=`0 ${node.content_inset_right??0}px 0 0`;
  if(node.text_align!==undefined)element.style.textAlign=node.text_align==='center'?'center':node.text_align==='end'?'end':'start';
  element.textContent=laid.lines.join('\n');
 }
 /** Backing-store pixels per CSS pixel: the host scale times any CSS zoom the display stage applies to the surface, so a zoomed stage stays sharp. */
 private canvas_ratio(frame:RenderFrame):number{
  let zoom=1;const width=frame.viewport.width;
  if(width>0){const measured=this.surface.getBoundingClientRect().width;if(Number.isFinite(measured)&&measured>0)zoom=measured/width;}
  const ratio=frame.viewport.scale*zoom;return Number.isFinite(ratio)?Math.min(4,Math.max(1,ratio)):1;
 }
 /** Track color of a progress bar: the node background unless it is fully transparent, then the themed raised surface. */
 private progress_track(background:string|undefined):string{
  const clear=background===undefined||background==='transparent'||/^#[0-9a-fA-F]{6}00$/.test(background);
  return clear?this.theme.colors.raised??this.theme.colors.surface??'transparent':background;
 }
 private draw_canvas(node:RenderFrame['nodes'][number],canvas:HTMLCanvasElement,frame:RenderFrame):void{
  const primitives=node.draw??[];
  const resource=this.reconciler.nodes.get(node.id);if(!resource)return;resource.draw_generation++;const owned_generation=resource.draw_generation;resource.release_draw_assets();resource.release_draw_assets=()=>undefined;
  const ratio=this.canvas_ratio(frame),css_width=Math.max(0,node.bounds.width),css_height=Math.max(0,node.bounds.height),pixel_width=Math.ceil(css_width*ratio),pixel_height=Math.ceil(css_height*ratio);
  if(canvas.width!==pixel_width)canvas.width=pixel_width;if(canvas.height!==pixel_height)canvas.height=pixel_height;
  const context=canvas.getContext('2d');if(!context)return;
  // Per-axis scale maps CSS units exactly onto the rounded-up backing store, so fractional sizes are not stretched.
  context.setTransform(css_width>0?pixel_width/css_width:ratio,0,0,css_height>0?pixel_height/css_height:ratio,0,0);context.clearRect(0,0,css_width,css_height);
  const images=new Map<string,DecodedAsset>();const releases:(()=>void)[]=[];const generation=frame.revision;
  const paint=():void=>{if(this.disposed||this.frame?.revision!==generation)return;context.clearRect(0,0,css_width,css_height);const result=draw_primitives({context,primitives,theme:this.theme,max_primitives:this.max_draw,image:path=>images.get(path)?.image});if(!result.ok)this.report(result.error);};paint();
  const revision=node.asset?.interface_id; // draw images are scoped by the active frame package, supplied below by set_interface_id.
  const interface_id=revision??this.interface_id;
  const paths=[...new Set(primitives.flatMap(primitive=>primitive.kind==='image'?[primitive.asset]:[]))];
  if(!interface_id||!paths.length)return;
  resource.release_draw_assets=()=>{for(const release of releases)release();releases.length=0;images.clear();};
  for(const path of paths)void this.assets.acquire({interface_id,path}).then(result=>{if(!result.ok){this.report(result.error);return;}if(this.disposed||this.frame?.revision!==generation||resource.draw_generation!==owned_generation){result.value.release();return;}releases.push(result.value.release);images.set(path,result.value.asset);paint();}).catch(()=>this.report({code:'canvas_asset',message:'Canvas image could not be decoded.',retryable:true}));
 }
 private interface_id?:string;
 set_interface_id(revision:string):void{this.interface_id=revision;}
 current_frame():RenderFrame|undefined{return this.frame;}
 dispose():void{if(this.disposed)return;this.disposed=true;this.reconciler.dispose();this.frame=undefined;this.surface.removeAttribute('aria-label');}
}
