import type { ControlScheme, GestureConfiguration, Result } from '@smoothie-control/contracts';
import { default_gesture_bindings, validate_gesture_configuration } from '@smoothie-control/core';
import { boundary_error, failure, success } from '../result';
import type { BrowserDatabase } from './browser_database';

/** Separate records preserve appearance settings and allow each physical scheme its own bindings. */
export class GestureSettingsRepository {
 constructor(private readonly database:BrowserDatabase) {}
 /** Read validated preferences; missing records use defaults, corrupt/future records remain untouched. */
 async read(scheme:ControlScheme):Promise<Result<GestureConfiguration>> {
  if(!valid_scheme(scheme))return failure('gesture_scheme','Unknown control scheme.',false);
  try {
   const record=await this.database.settings.get(`gestures.v1.${scheme}`);
   if(!record)return success({version:1,long_ms:650,gap_ms:300,bindings:scheme==='none'?{}:default_gesture_bindings(scheme!=='two_button')});
   if(record.version!==1)return failure('gesture_version','Saved button preferences use an unsupported version.',false);
   const value:unknown=JSON.parse(record.value);
   return validate_gesture_configuration(value)?success(value):failure('gesture_settings_invalid','Saved button preferences are invalid or newer than this application.',false);
  }catch(error){return {ok:false,error:boundary_error(error,'Read button preferences')};}
 }
 /** Commit and read back a plain JSON record; a newer schema is never overwritten. */
 async write(scheme:ControlScheme,value:GestureConfiguration):Promise<Result<void>> {
  if(!valid_scheme(scheme)||!validate_gesture_configuration(value))return failure('gesture_settings_invalid','Invalid button preferences.',false);
  const serialized=JSON.stringify({version:value.version,long_ms:value.long_ms,gap_ms:value.gap_ms,bindings:value.bindings});
  try {
   return await this.database.transaction('rw',this.database.settings,async()=>{
    const key=`gestures.v1.${scheme}`;const previous=await this.database.settings.get(key);
    if(previous){
     if(previous.version!==1)return failure('gesture_version','Newer button preferences cannot be overwritten.',false);
     try {const stored:unknown=JSON.parse(previous.value);if(stored&&typeof stored==='object'&&'version' in stored&&stored.version!==1)return failure('gesture_version','Newer button preferences cannot be overwritten.',false);if(!validate_gesture_configuration(stored))return failure('gesture_settings_invalid','Saved button preferences require explicit recovery.',false);}catch{return failure('gesture_settings_invalid','Saved button preferences require explicit recovery.',false);}
    }
    await this.database.settings.put({key,version:1,value:serialized});
    const readback=await this.database.settings.get(key);
    if(readback?.value!==serialized)throw new Error('Button preference readback failed; transaction aborted.');
    return success(undefined);
   });
  }catch(error){return {ok:false,error:boundary_error(error,'Save button preferences')};}
 }
}
/** Reject fabricated scheme names before constructing a storage key. */
function valid_scheme(value:unknown):value is ControlScheme {return ['none','encoder','cross','two_button'].includes(String(value));}
