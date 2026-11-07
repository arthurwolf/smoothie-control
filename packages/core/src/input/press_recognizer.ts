import type { ButtonTransition, GestureAction, GestureBindings, GestureConfiguration, PressButton, RecognizedPress } from '@smoothie-control/contracts';

const BUTTONS:readonly PressButton[]=['enter','next','back','previous','up','down','left','right'];
interface PressState { down?:number; clicks:number; released?:number; consumed:boolean; quiet_until:number }
interface PressTiming {long_ms:number;gap_ms:number}

/** Pure, bounded recognizer. Hosts feed debounced edges and tick at deadline(). */
export class PressRecognizer {
 private readonly states=new Map<PressButton,PressState>();
 private now=0;
 private readonly timing:PressTiming;
 constructor(timing:PressTiming={long_ms:650,gap_ms:300}) {
  if(!valid_timing(timing))throw new RangeError('Invalid press recognition timing');
  this.timing={...timing};
 }
 /** Cancel on navigation, blur, disconnect, scheme change and disposal. */
 cancel():void {this.states.clear();}
 /** Advance time without a physical transition; never schedule a host timer here. */
 tick(timestamp:number):RecognizedPress[] {
  if(!Number.isFinite(timestamp)||timestamp<this.now)return [];
  this.now=timestamp;const result:RecognizedPress[]=[];
  for(const [button,state] of this.states) {
   if(state.down!==undefined&&!state.consumed&&timestamp>=state.down+this.timing.long_ms) {
    result.push({button,gesture:'long',timestamp:state.down+this.timing.long_ms});state.consumed=true;state.clicks=0;state.released=undefined;
   } else if(state.down===undefined&&state.clicks>0&&state.released!==undefined&&timestamp>=state.released+this.timing.gap_ms) {
    result.push({button,gesture:state.clicks===1?'single':'double',timestamp:state.released+this.timing.gap_ms});state.clicks=0;state.released=undefined;
   }
  }
  return result.sort((a,b)=>a.timestamp-b.timestamp||(a.button<b.button?-1:a.button>b.button?1:0));
 }
 /** Consume one debounced edge. Duplicate/autorepeated downs never count as clicks. */
 feed(edge:ButtonTransition):RecognizedPress[] {
  if(!BUTTONS.includes(edge.button)||!Number.isFinite(edge.timestamp)||edge.timestamp<this.now)return [];
  const result=this.tick(edge.timestamp);if(edge.repeat)return result;
  let state=this.states.get(edge.button);
  if(!state){state={clicks:0,consumed:false,quiet_until:0};this.states.set(edge.button,state);}
  if(edge.pressed) {
   if(state.down!==undefined)return result;
   state.down=edge.timestamp;state.consumed=edge.timestamp<state.quiet_until;
   if(!state.consumed)state.quiet_until=0;
  } else if(state.down!==undefined) {
   state.down=undefined;
   if(state.consumed){state.consumed=false;if(state.quiet_until>0)state.quiet_until=edge.timestamp+this.timing.gap_ms;return result;}
   state.clicks++;state.released=edge.timestamp;
   if(state.clicks===3){result.push({button:edge.button,gesture:'triple',timestamp:edge.timestamp});state.clicks=0;state.released=undefined;state.quiet_until=edge.timestamp+this.timing.gap_ms;}
  }
  return result;
 }
 /** Earliest required monotonic wakeup, or undefined when no recognition is pending. */
 deadline():number|undefined {
  let deadline:number|undefined;
  for(const state of this.states.values()) {
   const next=state.down!==undefined&&!state.consumed?state.down+this.timing.long_ms:state.down===undefined&&state.clicks>0&&state.released!==undefined?state.released+this.timing.gap_ms:undefined;
   if(next!==undefined&&(deadline===undefined||next<deadline))deadline=next;
  }
  return deadline;
 }
}

/** Defaults deliberately keep both chronological Back and hierarchical Parent. */
export function default_gesture_bindings(has_back:boolean):GestureBindings & {enter:NonNullable<GestureBindings['enter']>} {
 const enter={long:{kind:'context_menu'},double:{kind:has_back?'previous_screen':'history_back'},triple:{kind:'gesture_help'}} as const;
 const other={long:{kind:'home'},double:{kind:'parent',levels:1},triple:{kind:'gesture_help'}} as const;
 return has_back?{enter,back:other}:{enter,next:other};
}
/** Restrict timings to finite, practical millisecond ranges; configuration is not executable code. */
function valid_timing(value:PressTiming):boolean {return Number.isInteger(value.long_ms)&&value.long_ms>=350&&value.long_ms<=3000&&Number.isInteger(value.gap_ms)&&value.gap_ms>=150&&value.gap_ms<=1000;}
/** JSON object guard shared by the configuration validator. */
function record(value:unknown):value is Record<string,unknown> {return value!==null&&typeof value==='object'&&!Array.isArray(value);}
/** Validate one descriptor before allowing settings to select it. */
export function validate_gesture_action(value:unknown):value is GestureAction {
 if(!record(value))return false;
 if(['none','home','history_back','previous_screen','favorites','context_menu','item_help','gesture_help','fine_coarse','reset_default','revert_edit','first','last','machine_controls','brightness'].includes(String(value.kind)))return Object.keys(value).length===1;
 if(value.kind==='parent')return Object.keys(value).length===2&&Number.isInteger(value.levels)&&Number(value.levels)>=1&&Number(value.levels)<=32;
 if(value.kind==='open_screen')return Object.keys(value).length===2&&typeof value.path==='string'&&value.path.length>0&&new TextEncoder().encode(value.path).length<=256&&!/[\\\x00-\x20\x7f:?#%]/.test(value.path)&&!value.path.startsWith('/')&&value.path.split('/').every(part=>part!==''&&part!=='.'&&part!=='..');
 if(value.kind==='run_macro')return Object.keys(value).length===2&&typeof value.macro_id==='string'&&/^[a-zA-Z0-9_-]{1,96}$/.test(value.macro_id);
 if(value.kind==='increment')return Object.keys(value).length===2&&typeof value.value==='number'&&Number.isFinite(value.value)&&value.value>0&&value.value<=1e9;
 if(value.kind==='reorder')return (value.operation==='select'?Object.keys(value).length===3&&typeof value.id==='string'&&new TextEncoder().encode(value.id).length>0&&new TextEncoder().encode(value.id).length<=128&&!/[\x00-\x1f\x7f]/.test(value.id):Object.keys(value).length===2&&['open','move_up','move_down','save','cancel'].includes(String(value.operation)));
 if(value.kind==='brightness_presets')return Object.keys(value).length===2&&Array.isArray(value.values)&&value.values.length>0&&value.values.length<=16&&value.values.every(item=>typeof item==='number'&&Number.isFinite(item)&&item>=0&&item<=100);
 return false;
}
/** Reject unsupported versions and malformed bindings rather than silently changing defaults. */
export function validate_gesture_configuration(value:unknown):value is GestureConfiguration {
 if(!record(value)||Object.keys(value).some(key=>!['version','long_ms','gap_ms','bindings'].includes(key))||value.version!==1||!valid_timing({long_ms:Number(value.long_ms),gap_ms:Number(value.gap_ms)})||typeof value.long_ms!=='number'||typeof value.gap_ms!=='number'||!record(value.bindings))return false;
 return Object.entries(value.bindings).every(([button,bindings])=>BUTTONS.includes(button as PressButton)&&record(bindings)&&Object.entries(bindings).every(([gesture,action])=>['long','double','triple'].includes(gesture)&&validate_gesture_action(action)));
}
