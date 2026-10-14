import type {ContentPath,NodeDefinition,RenderFrame,RequestKey,ScreenDefinition,ScreenLifecycle,ThemeTokens} from "@smoothie-control/contracts";
import {StateStore} from "../state/state_store.ts";
import {BindingCache} from "../render/scene_builder.ts";
import type {InputState} from "../input/input_router.ts";
import type {ScrollOffset} from "../layout/flex.ts";
import type {TextDraft} from "../input/text_editing.ts";
export interface ScreenSession {id:number;path:ContentPath;package_revision:string;definition:ScreenDefinition;lifecycle:ScreenLifecycle;state:StateStore;cache:BindingCache;input:InputState;scroll:Map<string,ScrollOffset>;drafts:Map<string,string|number|boolean>;text_edits:Map<string,TextDraft>;definitions:ReadonlyMap<string,NodeDefinition>;frame?:RenderFrame;plugin_session_id?:number;scene_revision?:number;theme_chain?:ReadonlyMap<string,ThemeTokens>}
export interface LoadCandidate {key:RequestKey;path:ContentPath;mode:"push"|"replace";package_revision:string;started_at:number;screen_path?:ContentPath;definition?:ScreenDefinition;themes?:Map<string,ThemeTokens>;reset_stack?:boolean;completion_key?:RequestKey;plugin_session_id?:number;owner_plugin_session_id?:number;scene_revision?:number}
/** Candidate activation creates fresh state only after content validation. */
export function create_screen(args:{id:number;path:ContentPath;package_revision:string;definition:ScreenDefinition;plugin_session_id?:number;scene_revision?:number;theme_chain?:ReadonlyMap<string,ThemeTokens>}):ScreenSession{return {...args,lifecycle:"ready",state:new StateStore(args.definition.state_defaults),cache:new BindingCache(),input:{focus_id:args.definition.initial_focus},scroll:new Map(),drafts:new Map(),text_edits:new Map(),definitions:new Map()};}
/** Copy mutable instance state before dispatch, preserving immutable content. */
export function clone_screen(s:ScreenSession):ScreenSession{return {...s,state:s.state.clone(),cache:s.cache.clone(),input:{...s.input,...(s.input.capture?{capture:{...s.input.capture}}:{})},scroll:new Map([...s.scroll].map(([k,v])=>[k,{...v}])),drafts:new Map(s.drafts),text_edits:new Map([...s.text_edits].map(([k,v])=>[k,{...v}]))};}
