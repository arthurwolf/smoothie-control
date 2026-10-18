import {failure,success,type CoreEvent,type Limits,type Result} from "@smoothie-control/contracts";
import {is_scalar_text,utf8_size} from "../content/limits.ts";
const INPUT_KINDS=new Set(["pointer_down","pointer_move","pointer_up","pointer_cancel","focus_next","focus_previous","focus_move","focus","select_item","scroll","activate","back","adjust","key","text","composition_start","composition_update","composition_end","joystick"]);
const SOURCES=new Set(["touch","pointer","encoder","button","keyboard","joystick","platform"]);
/** Validate event envelope before transactional copying or adapter invocation. */
export function validate_event_time(event:CoreEvent,previous:number,limits:Limits):Result<void>{
 if(!Number.isSafeInteger(event.now_ms)||event.now_ms<previous)return failure("invalid_time","Event clock must be monotonic safe milliseconds");
 if("key" in event&&event.key!==undefined&&(!Number.isInteger(event.key.session_id)||event.key.session_id<1||event.key.session_id>4294967295||!Number.isInteger(event.key.request_id)||event.key.request_id<1||event.key.request_id>4294967295))return failure("invalid_content","Invalid request key");
 if(event.kind==="input"){
  const e=event.event;const text=(value:string):boolean=>typeof value==="string"&&is_scalar_text(value)&&utf8_size(value)<=limits.max_string_bytes;
  if(!INPUT_KINDS.has(e.kind)||!SOURCES.has(e.source)||typeof e.repeat!=="boolean"||!Number.isSafeInteger(e.timestamp)||e.timestamp>event.now_ms||e.timestamp<0)return failure("invalid_content","Invalid normalized input envelope");
  if("x" in e&&(!Number.isFinite(e.x)||!Number.isFinite(e.y)||Math.abs(e.x)>16777216||Math.abs(e.y)>16777216)||"delta" in e&&(!Number.isFinite(e.delta)||Math.abs(e.delta)>16777216)||"dx" in e&&(!Number.isFinite(e.dx)||!Number.isFinite(e.dy)||Math.abs(e.dx)>16777216||Math.abs(e.dy)>16777216))return failure("invalid_content","Invalid input coordinates or adjustment");
  if("id" in e&&(!Number.isInteger(e.id)||e.id<-2147483648||e.id>2147483647)||"text" in e&&!text(e.text)||"node_id" in e&&(!e.node_id||!text(e.node_id))||"item_key" in e&&(!e.item_key||!text(e.item_key)))return failure("invalid_content","Invalid input identifier or text");
  if("edit_mode" in e&&e.edit_mode!==undefined&&e.edit_mode!=="append"&&e.edit_mode!=="replace")return failure("invalid_content","Unknown text edit mode");
  if(e.kind==="focus_move"&&!["up","down","left","right"].includes(e.direction))return failure("invalid_content","Unknown focus direction");
  if(e.kind==="key"&&(!text(e.key)||e.modifiers.length>8||e.modifiers.some(m=>!["shift","control","alt","meta"].includes(m))))return failure("invalid_content","Invalid keyboard event");
 }
 return success(undefined);
}
