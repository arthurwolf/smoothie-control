import {failure,success,type Limits,type Result} from "@smoothie-control/contracts";
import type {ScreenSession} from "./screen_session.ts";
/** Guard stack admission before allocating a candidate load. */
export function can_navigate(stack:readonly ScreenSession[],mode:"push"|"replace",limits:Limits):Result<void>{return mode==="push"&&stack.length>=limits.max_navigation_depth?failure("limit_exceeded","Navigation stack is full"):success(undefined);}
/** Navigation commits only validated candidates; suspended state remains pinned. */
export function commit_navigation(stack:ScreenSession[],candidate:ScreenSession,mode:"push"|"replace"):ScreenSession|undefined{const previous=stack[stack.length-1];if(previous){previous.lifecycle=mode==="replace"?"disposed":"suspended";previous.input={focus_id:previous.input.focus_id};for(const edit of previous.text_edits.values()){edit.composition="";edit.is_composing=false;}}if(mode==="replace"&&previous)stack.pop();candidate.lifecycle="visible";stack.push(candidate);return mode==="replace"?previous:undefined;}
