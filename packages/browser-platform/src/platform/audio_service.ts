import type { AssetReference, JsonValue, Result, Tone } from '@smoothie-control/contracts';
import { success, failure, boundary_error } from '../result';
import type { PackageRepository } from '../content/package_repository';
/** No alert backlog: suspended audio yields a recoverable gesture-required result. */
export class AudioService {
 private pending=new Set<string>();private context?:AudioContext;private active=new Map<string,{gain:GainNode;stop:()=>void;finish:(result:Result<JsonValue>)=>void}>();private muted=true;private volume=0.3;private disposed=false;
 constructor(private readonly create_context:()=>AudioContext,private readonly repository:PackageRepository,private readonly max_bytes=4*1024*1024,private readonly max_active=8){}
 configure(enabled:boolean,volume:number):void{this.muted=!enabled;this.volume=Math.min(1,Math.max(0,Number.isFinite(volume)?volume:0));for(const entry of this.active.values())entry.gain.gain.value=this.volume;if(this.muted)for(const id of this.active.keys())this.cancel(id);}
 async unlock():Promise<Result<void>>{if(this.disposed)return failure('disposed','Audio service closed.',false);try{this.context??=this.create_context();await this.context.resume();return this.context.state==='running'?success(undefined):failure('audio_gesture_required','Enable sound with an explicit browser gesture.');}catch(error){return {ok:false,error:boundary_error(error,'Enable browser sound')};}}
 async play(input:{id:string;asset?:AssetReference;tone?:Tone;signal:AbortSignal}):Promise<Result<JsonValue>>{
  if(this.disposed||input.signal.aborted)return failure('cancelled','Sound request retired.');if(this.muted)return success({muted:true});
  const context=this.context;if(!context||context.state!=='running')return failure('audio_gesture_required','Enable sound in appearance settings before playback.');
  if(this.active.size+this.pending.size>=this.max_active||this.active.has(input.id)||this.pending.has(input.id))return failure('audio_limit','Too many current sound requests.');
  this.pending.add(input.id);let source:AudioScheduledSourceNode|undefined;let gain:GainNode;
  try{gain=context.createGain();gain.gain.value=this.volume;gain.connect(context.destination);}catch(error){this.pending.delete(input.id);return {ok:false,error:boundary_error(error,'Create browser audio output')};}
  try{
   if(input.asset){const bytes=await this.repository.read(input.asset.package_revision,input.asset.path,this.max_bytes,input.signal);if(!bytes.ok){gain.disconnect();return bytes;}const buffer=await context.decodeAudioData(bytes.value.slice().buffer);if(buffer.duration>30||buffer.numberOfChannels*buffer.length>4*1024*1024){gain.disconnect();return failure('audio_limit','Decoded sound exceeds host limits.',false);}const player=context.createBufferSource();player.buffer=buffer;source=player;}
   else if(input.tone){if(!Number.isFinite(input.tone.frequency_hz)||input.tone.frequency_hz<20||input.tone.frequency_hz>20000||!Number.isFinite(input.tone.duration_ms)||input.tone.duration_ms<1||input.tone.duration_ms>10000){gain.disconnect();return failure('audio_limit','Tone parameters exceed host limits.',false);}const oscillator=context.createOscillator();oscillator.frequency.value=input.tone.frequency_hz;source=oscillator;}
   else{gain.disconnect();return failure('sound_missing','Sound request has no tone or package asset.',false);}
   if(this.disposed||input.signal.aborted||this.muted){source.disconnect();gain.disconnect();return failure('cancelled','Sound decode retired.');}
   const owned_source=source;owned_source.connect(gain);
   return await new Promise<Result<JsonValue>>(resolve=>{let finished=false;const finish=(result:Result<JsonValue>):void=>{if(finished)return;finished=true;input.signal.removeEventListener('abort',abort);owned_source.onended=null;owned_source.disconnect();gain.disconnect();this.active.delete(input.id);resolve(result);};const stop=():void=>{try{owned_source.stop();}catch{}finish(failure('cancelled','Sound playback cancelled.'));};const abort=():void=>stop();this.pending.delete(input.id);this.active.set(input.id,{gain,stop,finish});input.signal.addEventListener('abort',abort,{once:true});owned_source.onended=()=>finish(success(null));try{owned_source.start();if(input.tone)owned_source.stop(context.currentTime+input.tone.duration_ms/1000);}catch(error){finish({ok:false,error:boundary_error(error,'Start sound')});}});
  }catch(error){source?.disconnect();gain.disconnect();return {ok:false,error:boundary_error(error,'Play package sound')};}finally{this.pending.delete(input.id);}
 }
 cancel(id:string):void{this.active.get(id)?.stop();}
 async dispose():Promise<void>{this.disposed=true;for(const entry of [...this.active.values()])entry.stop();const context=this.context;this.context=undefined;await context?.close();}
}
