/** Semantic roles are independent of a host's physical pin or keyboard key. */
export type PressButton = 'enter'|'next'|'back'|'previous'|'up'|'down'|'left'|'right';
export type PressGesture = 'single'|'long'|'double'|'triple';
/** Commands remain subject to the host's normal availability and permission checks. */
export type GestureAction =
 | {readonly kind:'none'|'home'|'history_back'|'previous_screen'|'favorites'|'context_menu'|'item_help'|'gesture_help'|'fine_coarse'|'reset_default'|'revert_edit'|'first'|'last'|'machine_controls'|'brightness'}
 | {readonly kind:'parent';readonly levels:number}
 | {readonly kind:'open_screen';readonly path:string}
 | {readonly kind:'run_macro';readonly macro_id:string}
 | {readonly kind:'increment';readonly value:number}
 | {readonly kind:'reorder';readonly operation:'open'|'select'|'move_up'|'move_down'|'save'|'cancel';readonly id?:string}
 | {readonly kind:'brightness_presets';readonly values:readonly number[]};
export type GestureBindings = Partial<Record<PressButton,Partial<Record<Exclude<PressGesture,'single'>,GestureAction>>>>;
export interface GestureConfiguration {readonly version:1;readonly long_ms:number;readonly gap_ms:number;readonly bindings:GestureBindings}
/** Favorites are independent of the current physical control scheme and their YAML presentation. */
export interface FavoriteEntry {readonly id:string;readonly label:string;readonly action:Extract<GestureAction,{kind:'open_screen'|'run_macro'}>}
export interface FavoriteConfiguration {readonly version:1;readonly entries:readonly FavoriteEntry[]}
export interface ButtonTransition {readonly button:PressButton;readonly pressed:boolean;readonly timestamp:number;readonly repeat?:boolean}
export interface RecognizedPress {readonly button:PressButton;readonly gesture:PressGesture;readonly timestamp:number}
