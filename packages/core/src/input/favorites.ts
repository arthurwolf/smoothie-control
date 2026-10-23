import type {FavoriteConfiguration} from '@smoothie-control/contracts';
import {validate_gesture_action} from './press_recognizer';

const record=(value:unknown):value is Record<string,unknown>=>value!==null&&typeof value==='object'&&!Array.isArray(value);
/** Strict versioned data, never arbitrary actions or renderer-owned persistence. UTF-8 limits match native. */
export function validate_favorite_configuration(value:unknown):value is FavoriteConfiguration {
 if(!record(value)||Object.keys(value).length!==2||value.version!==1||!Array.isArray(value.entries)||value.entries.length>32)return false;
 const ids=new Set<string>();
 return value.entries.every(entry=>{
  if(!record(entry)||Object.keys(entry).length!==3||typeof entry.id!=='string'||!/^[a-zA-Z0-9_-]{1,64}$/.test(entry.id)||ids.has(entry.id)||typeof entry.label!=='string'||!entry.label.replace(/ /g,'')||/[\x00-\x1f\x7f]/.test(entry.label)||new TextEncoder().encode(entry.label).length>128||!validate_gesture_action(entry.action)||!['open_screen','run_macro'].includes(entry.action.kind))return false;
  ids.add(entry.id);return true;
 });
}
