import type { AssetMetrics, AssetReference, Result, ScError } from '@smoothie-control/contracts';
import { success, failure, boundary_error } from '../result';
import type { ContentFiles } from '../content/content_files';
import { media_type_for } from '../content/media_types';
/** Largest compressed image read from content storage. */
const MAX_IMAGE_BYTES=16*1024*1024;
export interface DecodedAsset {readonly image:ImageBitmap;readonly url:string;readonly width:number;readonly height:number;}
interface Entry {refs:number;last:number;promise:Promise<Result<DecodedAsset>>;decoded?:DecodedAsset;byte_length?:number;controller:AbortController;}
/** Cache identity is interface id, path and the interface's content generation (bumped on import or edit). SVG never enters DOM. */
export class AssetCache {
 private decoding=0;private waiters:{signal:AbortSignal;resolve:(result:Result<()=>void>)=>void;abort:()=>void}[]=[];
 private entries=new Map<string,Entry>();private metrics=new Map<string,AssetMetrics>();private pixels=0;private pending_pixels=0;private pending_bytes=0;private compressed_bytes=0;private disposed=false;private order=0;
 constructor(private readonly content_files:Pick<ContentFiles,'read'|'generation'>,private readonly decode:(blob:Blob)=>Promise<ImageBitmap>,private readonly urls:Pick<typeof URL,'createObjectURL'|'revokeObjectURL'>,private readonly max_pixels:number,private readonly changed:(reference:AssetReference)=>void,private readonly report:(error:ScError)=>void=()=>undefined){}
 private reference_key(reference:AssetReference):string{return reference.interface_id+'\0'+reference.path;}
 generation(interface_id:string):number{return this.content_files.generation(interface_id);}
 metrics_for(reference:AssetReference):AssetMetrics|undefined{return this.metrics.get(this.reference_key(reference)+'\0'+this.content_files.generation(reference.interface_id));}
 async acquire(reference:AssetReference):Promise<Result<{asset:DecodedAsset;release:()=>void}>>{
  if(this.disposed)return failure('disposed','Asset cache is closed.',false);
  const media_type=media_type_for(reference.path);
  // Native image decoders accept raster formats only in this version.
  if(!['image/png','image/jpeg','image/webp','image/gif','image/avif'].includes(media_type))return failure('unsupported_image','Package image format is unsupported; use bounded raster assets.',false);
  const key=this.reference_key(reference)+'\0'+this.content_files.generation(reference.interface_id);let entry=this.entries.get(key);
  if(!entry){this.evict(0);if(this.entries.size>=1024)return failure('asset_cache_limit','Too many live decoded assets.',false);const controller=new AbortController();entry={refs:0,last:++this.order,controller,promise:Promise.resolve(failure('asset_loading','Image decode not started.'))};const owned=entry;
   owned.promise=(async():Promise<Result<DecodedAsset>>=>{
    const slot=await this.reserve_decode(controller.signal);if(!slot.ok)return slot;let reserved_pixels=0,reserved_bytes=0;try{
    const bytes=await this.content_files.read(reference.interface_id,reference.path,MAX_IMAGE_BYTES,controller.signal);if(!bytes.ok)return bytes;const byte_length=bytes.value.byteLength;
    this.evict(this.pending_pixels,this.pending_bytes+byte_length);if(this.compressed_bytes+this.pending_bytes+byte_length>64*1024*1024)return failure('asset_memory_limit','Pending and retained image bytes exceed host limits.',false);this.pending_bytes+=byte_length;reserved_bytes=byte_length;
    // Parse dimensions before decode to reject compressed pixel bombs for supported headers.
    const dimensions=raster_dimensions(bytes.value,media_type);if(!dimensions.ok)return dimensions;
    const expected_pixels=dimensions.value.width*dimensions.value.height;this.evict(this.pending_pixels+expected_pixels,this.pending_bytes);if(this.pixels+this.pending_pixels+expected_pixels>this.max_pixels)return failure('pixel_limit','Pending and retained image dimensions exceed host limit.',false);this.pending_pixels+=expected_pixels;reserved_pixels=expected_pixels;
    try{const blob=new Blob([bytes.value.slice().buffer],{type:media_type});const image=await this.decode(blob);this.pending_pixels-=reserved_pixels;reserved_pixels=0;this.pending_bytes-=reserved_bytes;reserved_bytes=0;
     if(this.disposed||controller.signal.aborted){image.close();return failure('cancelled','Image decode retired.');}
     if(image.width*image.height>this.max_pixels){image.close();return failure('pixel_limit','Decoded image exceeds host pixel limit.',false);}
     this.evict(this.pending_pixels+image.width*image.height,this.pending_bytes+byte_length);if(this.pixels+this.pending_pixels+image.width*image.height>this.max_pixels||this.compressed_bytes+this.pending_bytes+byte_length>64*1024*1024){image.close();return failure('pixel_limit','Live images exceed host pixel memory limit.',false);}
     let url:string;try{url=this.urls.createObjectURL(blob);}catch(error){image.close();throw error;}const decoded={image,url,width:image.width,height:image.height};owned.decoded=decoded;owned.byte_length=byte_length;this.compressed_bytes+=byte_length;this.pixels+=image.width*image.height;
     this.metrics.set(key,{width:image.width,height:image.height});this.changed(reference);return success(decoded);
    }catch(error){return {ok:false,error:boundary_error(error,'Decode package image')};}
    }finally{this.pending_pixels-=reserved_pixels;this.pending_bytes-=reserved_bytes;slot.value();}
   })().catch(error=>({ok:false as const,error:boundary_error(error,'Acquire decoded asset')}));this.entries.set(key,owned);
  }
  entry.refs++;entry.last=++this.order;const owned=entry;const result=await owned.promise;
  let released=false;const release=():void=>{if(released)return;released=true;owned.refs--;this.evict(0);};
  if(!result.ok){release();if(owned.refs===0)this.remove(key,owned);return result;}
  if(this.disposed){release();return failure('cancelled','Image cache disposed.');}return success({asset:result.value,release});
 }
 /** Bound compressed reads and native decode work independently from retained pixels. */
 private reserve_decode(signal:AbortSignal):Promise<Result<()=>void>>{
  if(this.disposed||signal.aborted)return Promise.resolve(failure('cancelled','Image decode retired.'));
  const release=():()=>void=>{let released=false;return ()=>{if(released)return;released=true;this.decoding--;const next=this.waiters.shift();if(next){next.signal.removeEventListener('abort',next.abort);this.decoding++;next.resolve(success(release()));}};};
  if(this.decoding<8){this.decoding++;return Promise.resolve(success(release()));}
  if(this.waiters.length>=1024)return Promise.resolve(failure('asset_queue_limit','Image decode queue exceeded its bound.'));
  return new Promise(resolve=>{const abort=():void=>{const index=this.waiters.findIndex(waiter=>waiter.resolve===resolve);if(index>=0)this.waiters.splice(index,1);resolve(failure('cancelled','Queued image decode retired.'));};this.waiters.push({signal,resolve,abort});signal.addEventListener('abort',abort,{once:true});});
 }
 private evict(incoming:number,incoming_bytes=0):void{
  if(this.pixels+incoming<=this.max_pixels&&this.compressed_bytes+incoming_bytes<=64*1024*1024&&this.entries.size<1024)return;
  for(const [key,entry]of [...this.entries].sort((a,b)=>a[1].last-b[1].last)){if(this.pixels+incoming<=this.max_pixels&&this.compressed_bytes+incoming_bytes<=64*1024*1024&&this.entries.size<1024)break;if(entry.refs===0)this.remove(key,entry);}}
 private remove(key:string,entry:Entry):void{if(this.entries.get(key)!==entry)return;entry.controller.abort();this.entries.delete(key);this.metrics.delete(key);if(entry.decoded){this.pixels-=entry.decoded.width*entry.decoded.height;this.compressed_bytes-=entry.byte_length??0;try{entry.decoded.image.close();}finally{this.urls.revokeObjectURL(entry.decoded.url);}}}
 dispose():void{this.disposed=true;for(const [key,entry]of this.entries){try{this.remove(key,entry);}catch(error){this.report(boundary_error(error,'Release decoded image'));}}this.metrics.clear();}
}
/** Only PNG/JPEG/GIF dimensions are admitted until other headers are bounded too. */
function raster_dimensions(bytes:Uint8Array,type:string):Result<AssetMetrics>{
 const view=new DataView(bytes.buffer,bytes.byteOffset,bytes.byteLength);let width=0,height=0;
 if(type==='image/png'&&bytes.length>=24&&view.getUint32(0)===0x89504e47){width=view.getUint32(16);height=view.getUint32(20);}
 else if(type==='image/gif'&&bytes.length>=10){width=view.getUint16(6,true);height=view.getUint16(8,true);}
 else if(type==='image/jpeg'&&bytes.length>=4&&view.getUint16(0)===0xffd8){let offset=2;while(offset+4<=bytes.length){if(bytes[offset]!==255)break;const marker=bytes[offset+1]??0;offset+=2;if(marker===0xd9||marker===0xda)break;if(marker===0x01||(marker>=0xd0&&marker<=0xd7))continue;const length=view.getUint16(offset);if(length<2||offset+length>bytes.length)break;if([0xc0,0xc1,0xc2,0xc3,0xc5,0xc6,0xc7,0xc9,0xca,0xcb,0xcd,0xce,0xcf].includes(marker)&&length>=7){height=view.getUint16(offset+3);width=view.getUint16(offset+5);break;}offset+=length;}}
 else return failure('unsupported_image_header','This image header cannot be bounded before decode. Use PNG, JPEG or GIF.',false);
 return width>0&&height>0 ? success({width,height}):failure('invalid_image','Invalid or missing image dimensions.',false);
}
