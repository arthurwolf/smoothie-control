import type { AssetReference, AssetMetrics, MeasurementPort, Result, TextMeasureRequest, TextMetrics, ThemeTokens, ScError } from '@smoothie-control/contracts';
import { success, failure } from '../result';
import { lay_out_text, type LaidOutText, type TextLayoutOptions } from './text_layout';
/** The DOM paint font list and the canvas measure font list must stay identical, or breaks drift. */
export interface TextFont{readonly size:number;readonly weight:number;readonly letter_spacing?:number;readonly uppercase?:boolean;readonly mono?:boolean}
export const font_family=(style:{readonly mono?:boolean}):string=>style.mono?'"JetBrains Mono", ui-monospace, "DejaVu Sans Mono", monospace':'system-ui, sans-serif';
export const font_of=(style:TextFont):string=>`${style.weight} ${style.size}px ${font_family(style)}`;
/** Theme `letter_spacing` is in em; hosts take pixels. */
export const letter_spacing_of=(style:TextFont):string=>`${(style.letter_spacing??0)*style.size}px`;
// Do not retain a long message or all of its decreasing ellipsis candidates.
const MAX_CACHED_LABEL = 1024;
const MAX_CACHED_FRAGMENT = 128;
const MAX_FACES = 8;
/** Measurement never dispatches. Font completion separately schedules a relayout. */
export class TextMeasurement implements MeasurementPort {
 private readonly widths = new Map<string, Map<string, number>>();
 private current_face?: string;
 private readonly baselines=new Map<string,globalThis.TextMetrics>();
 get layout_generation():number{return this.generation;}
 private theme_signature:string;private reported_roles=new Set<string>();private scale=1;private locale="und";private font_error:()=>void;private readonly context:CanvasRenderingContext2D|null;private cache=new Map<string,TextMetrics>();private layouts=new Map<string,LaidOutText>();private generation=0;private theme:ThemeTokens;private font_listener:()=>void;private disposed=false;
 constructor(private readonly document:Document,theme:ThemeTokens,private readonly asset_metrics:(reference:AssetReference)=>AssetMetrics|undefined,private readonly changed:(generation:number)=>void,private readonly max_entries=1024,private readonly report:(error:ScError)=>void=()=>undefined){
  this.theme=theme;this.theme_signature=JSON.stringify(theme);this.context=document.createElement('canvas').getContext('2d');this.font_listener=()=>this.invalidate();this.font_error=()=>{this.report({code:'font_fallback',message:'A browser font failed to load; system fonts remain in use.',retryable:true});this.invalidate();};document.fonts?.addEventListener('loadingdone',this.font_listener);document.fonts?.addEventListener('loadingerror',this.font_error);
 }
 set_environment(scale:number,locale:string):void{if(this.scale===scale&&this.locale===locale)return;this.scale=scale;this.locale=locale;this.invalidate();}
 set_theme(theme:ThemeTokens):void{const signature=JSON.stringify(theme);if(this.theme_signature===signature)return;this.theme_signature=signature;this.theme=theme;this.reported_roles.clear();this.invalidate();}
 private invalidate():void{if(this.disposed)return;this.cache.clear();this.layouts.clear();this.baselines.clear();this.widths.clear();this.current_face=undefined;this.generation++;this.changed(this.generation);}
 measure_text(request:TextMeasureRequest):Result<TextMetrics>{
  if(this.disposed||!this.context)return failure('measurement_unavailable','Canvas text measurement is unavailable.',false);
  if(!Number.isFinite(request.max_width)||request.max_width<0||request.text.length>16384)return failure('measurement_limit','Text measurement exceeded host limits.',false);
  if(!this.theme.text[request.text_role]&&!this.reported_roles.has(request.text_role)&&this.reported_roles.size<16){this.reported_roles.add(request.text_role);this.report({code:'text_role_fallback',message:'An unavailable text role uses the theme body style.',retryable:false});}
  const token=this.theme.text[request.text_role]??this.theme.text.body??{size:16,weight:400,line_height:1.4};
  const style=request.font_size?{...token,size:request.font_size}:token;
  const key=request.text.length<=MAX_CACHED_LABEL?JSON.stringify([request.theme_id,this.scale,this.locale,request.generation,this.generation,request.text_role,request.text,request.max_width,request.wrap??null,request.max_lines??null,request.font_size??0,style.size,style.weight,style.line_height,style.letter_spacing??0,style.uppercase??false,style.mono??false]):undefined;const cached=key===undefined?undefined:this.cache.get(key);if(cached)return success(cached);
  const context=this.context;
  // The renderer re-runs the same layout (`layout`) to paint exactly the lines counted here.
  const laid=this.layout(request.text,style,{max_width:request.max_width,...(request.wrap!==undefined?{wrap:request.wrap}:{}),...(request.max_lines!==undefined?{max_lines:request.max_lines}:{})});
  if(!laid)return failure('measurement_unavailable','Canvas text measurement is unavailable.',false);
  const font_key=font_of(style)+' '+letter_spacing_of(style);
  let font_metrics=this.baselines.get(font_key);
  if(!font_metrics){
   this.select_font(context,style);
   font_metrics=context.measureText('Mg');
   if(this.baselines.size>=Math.min(128,this.max_entries))this.baselines.clear();
   this.baselines.set(font_key,font_metrics);
  }
  const baseline=Number.isFinite(font_metrics.actualBoundingBoxAscent)?font_metrics.actualBoundingBoxAscent:style.size*0.8;
  // Fitted controls need room for the whole face, even with tight theme leading.
  const face_height=font_metrics.fontBoundingBoxAscent+font_metrics.fontBoundingBoxDescent;
  const line_height=Math.max(style.size*style.line_height,request.font_size&&Number.isFinite(face_height)?face_height+2:0);
  // Round the intrinsic advance up to the engine's 1/64 px grid. Rounding it down during
  // layout would make an exact-fit word wrap again when the browser paints the assigned box.
  const width=Math.min(request.max_width,Math.ceil(laid.widest*64)/64);
  const result={width,height:Math.max(1,laid.lines.length)*line_height,baseline,lines:laid.total_lines,line_height};
  if (key !== undefined && this.max_entries > 0) {
   if (this.cache.size >= this.max_entries) this.cache.delete(this.cache.keys().next().value ?? '');
   this.cache.set(key, result);
  }
  return success(result);
 }

 /** The measurement canvas is private. Change it only on a real face switch. */
 private select_font(context: CanvasRenderingContext2D, font: TextFont): string {
  const face = font_of(font);
  const spacing = letter_spacing_of(font);
  const key = face + ' ' + spacing;
  if (this.current_face !== key) {
   context.font = face;
   context.letterSpacing = spacing;
   this.current_face = key;
  }
  return key;
 }
 /** Lines to paint for a node: the same breaker, font and widths as `measure_text`, so paint matches the measured box. Undefined when no canvas context exists (the caller falls back to CSS wrapping). */
 layout(text:string,font:TextFont,options:TextLayoutOptions):LaidOutText|undefined{
  const context=this.context;if(this.disposed||!context)return undefined;
  const shown=font.uppercase?text.toLocaleUpperCase():text;
  const key = shown.length <= MAX_CACHED_LABEL ? JSON.stringify([
   font.size, font.weight, font.letter_spacing ?? 0, font.mono ?? false, shown,
   options.max_width, options.wrap ?? null, options.max_lines ?? null, options.overflow ?? null,
  ]) : undefined;
  const cached = key === undefined ? undefined : this.layouts.get(key);
  if (cached) return cached;
  const face = this.select_font(context, font);
  let widths = this.widths.get(face);
  if (!widths) {
   if (this.widths.size >= MAX_FACES) this.widths.delete(this.widths.keys().next().value ?? '');
   widths = new Map<string, number>();
   this.widths.set(face, widths);
  }
  const capacity = Math.ceil(this.max_entries / MAX_FACES);
  const laid = lay_out_text(shown, options, value => {
   if (value.length > MAX_CACHED_FRAGMENT || capacity <= 0) return context.measureText(value).width;
   const hit = widths.get(value);
   if (hit !== undefined) return hit;
   const width = context.measureText(value).width;
   if (widths.size >= capacity) widths.delete(widths.keys().next().value ?? '');
   widths.set(value, width);
   return width;
  });
  if (key !== undefined && this.max_entries > 0) {
   if (this.layouts.size >= this.max_entries) this.layouts.delete(this.layouts.keys().next().value ?? '');
   this.layouts.set(key, laid);
  }
  return laid;
 }
 measure_asset(reference:AssetReference):Result<AssetMetrics>{if(this.disposed)return failure('disposed','Measurement owner is closed.',false);return success(this.asset_metrics(reference)??{width:32,height:32});}
 dispose():void{this.disposed=true;this.document.fonts?.removeEventListener('loadingdone',this.font_listener);this.document.fonts?.removeEventListener('loadingerror',this.font_error);this.cache.clear();this.layouts.clear();this.baselines.clear();this.widths.clear();this.current_face=undefined;}
}
