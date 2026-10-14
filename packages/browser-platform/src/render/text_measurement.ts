import type { AssetReference, AssetMetrics, MeasurementPort, Result, TextMeasureRequest, TextMetrics, ThemeTokens, ScError } from '@smoothie-control/contracts';
import { success, failure } from '../result';
/** Measurement never dispatches. Font completion separately schedules a relayout. */
export class TextMeasurement implements MeasurementPort {
 private theme_signature:string;private reported_roles=new Set<string>();private scale=1;private locale="und";private font_error:()=>void;private readonly context:CanvasRenderingContext2D|null;private cache=new Map<string,TextMetrics>();private generation=0;private theme:ThemeTokens;private font_listener:()=>void;private disposed=false;
 constructor(private readonly document:Document,theme:ThemeTokens,private readonly asset_metrics:(reference:AssetReference)=>AssetMetrics|undefined,private readonly changed:(generation:number)=>void,private readonly max_entries=1024,private readonly report:(error:ScError)=>void=()=>undefined){
  this.theme=theme;this.theme_signature=JSON.stringify(theme);this.context=document.createElement('canvas').getContext('2d');this.font_listener=()=>this.invalidate();this.font_error=()=>{this.report({code:'font_fallback',message:'A browser font failed to load; system fonts remain in use.',retryable:true});this.invalidate();};document.fonts?.addEventListener('loadingdone',this.font_listener);document.fonts?.addEventListener('loadingerror',this.font_error);
 }
 set_environment(scale:number,locale:string):void{if(this.scale===scale&&this.locale===locale)return;this.scale=scale;this.locale=locale;this.invalidate();}
 set_theme(theme:ThemeTokens):void{const signature=JSON.stringify(theme);if(this.theme_signature===signature)return;this.theme_signature=signature;this.theme=theme;this.reported_roles.clear();this.invalidate();}
 private invalidate():void{if(this.disposed)return;this.cache.clear();this.generation++;this.changed(this.generation);}
 measure_text(request:TextMeasureRequest):Result<TextMetrics>{
  if(this.disposed||!this.context)return failure('measurement_unavailable','Canvas text measurement is unavailable.',false);
  if(!Number.isFinite(request.max_width)||request.max_width<0||request.text.length>16384)return failure('measurement_limit','Text measurement exceeded host limits.',false);
  if(!this.theme.text[request.text_role]&&!this.reported_roles.has(request.text_role)&&this.reported_roles.size<16){this.reported_roles.add(request.text_role);this.report({code:'text_role_fallback',message:'An unavailable text role uses the theme body style.',retryable:false});}
  const style=this.theme.text[request.text_role]??this.theme.text.body??{size:16,weight:400,line_height:1.4};
  const key=JSON.stringify([request.theme_id,this.scale,this.locale,request.generation,this.generation,request.text_role,request.text,request.max_width,style.size,style.weight,style.line_height]);const cached=this.cache.get(key);if(cached)return success(cached);
  const context=this.context;context.font=`${style.weight} ${style.size}px system-ui, sans-serif`;
  const width_limit=request.max_width;let max_width=0;let lines=0;
  // Wrap at Unicode scalars with word opportunities, retaining whitespace/newlines.
  for(const paragraph of request.text.split('\n')){
   let line='';let line_width=0;
   for(const token of paragraph.split(/(\s+)/u)){
    const combined=context.measureText(line+token).width;
    if(line && combined>width_limit){max_width=Math.max(max_width,line_width);lines++;line='';line_width=0;}
    if(context.measureText(token).width>width_limit&&width_limit>0){for(const scalar of token){const candidate=context.measureText(line+scalar).width;if(line&&candidate>width_limit){max_width=Math.max(max_width,line_width);lines++;line='';}line+=scalar;line_width=context.measureText(line).width;}}
    else{line+=token;line_width=context.measureText(line).width;}
   }
   max_width=Math.max(max_width,line_width);lines++;
  }
  const font_metrics=context.measureText('Mg');const baseline=Number.isFinite(font_metrics.actualBoundingBoxAscent)?font_metrics.actualBoundingBoxAscent:style.size*0.8;
  const line_height=style.size*style.line_height;
  const result={width:Math.min(width_limit,max_width),height:Math.max(1,lines)*line_height,baseline};
  if(this.cache.size>=this.max_entries)this.cache.delete(this.cache.keys().next().value??'');this.cache.set(key,result);return success(result);
 }
 measure_asset(reference:AssetReference):Result<AssetMetrics>{if(this.disposed)return failure('disposed','Measurement owner is closed.',false);return success(this.asset_metrics(reference)??{width:32,height:32});}
 dispose():void{this.disposed=true;this.document.fonts?.removeEventListener('loadingdone',this.font_listener);this.document.fonts?.removeEventListener('loadingerror',this.font_error);this.cache.clear();}
}
