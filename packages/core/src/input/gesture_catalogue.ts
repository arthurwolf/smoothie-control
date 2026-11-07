import type { GestureAction, GestureBindings, GestureConfiguration, PressButton } from '@smoothie-control/contracts';
import { default_gesture_bindings } from './press_recognizer';

/** This catalogue describes commands. It never executes them, including when used by help previews. */
export const GESTURE_ACTION_CATALOGUE:readonly {id:GestureAction['kind'];label:string;description:string}[]=[
 {id:'none',label:'No action',description:'Leave this special press unassigned.'},
 {id:'home',label:'Home',description:'Open this interface’s entry screen.'},
 {id:'parent',label:'Parent towards root',description:'Follow the declared menu hierarchy by the chosen number of levels.'},
 {id:'history_back',label:'History Back',description:'Return to the screen you visited before this one.'},
 {id:'previous_screen',label:'Switch to previous screen',description:'Alternate between the two most recent ordinary screens.'},
 {id:'open_screen',label:'Open chosen screen',description:'Open a bookmarked screen from this interface.'},
 {id:'favorites',label:'Favorites',description:'Open your configurable list of screen shortcuts.'},
 {id:'context_menu',label:'Contextual actions',description:'Show actions for the focused item or current screen.'},
 {id:'item_help',label:'Help for this item',description:'Read help for the focused control.'},
 {id:'gesture_help',label:'Special-press help',description:'Show the active bindings and illustrated press sequences.'},
 {id:'fine_coarse',label:'Toggle fine/coarse adjustment',description:'Remember an adjustment increment in this screen’s YAML.'},
 {id:'increment',label:'Choose adjustment increment',description:'Remember a positive increment for the focused input.'},
 {id:'reorder',label:'Reorder entries',description:'Open a focused reorder screen for this ordered list.'},
 {id:'reset_default',label:'Reset to authored default',description:'Reset the edit draft to the value declared by the screen author.'},
 {id:'revert_edit',label:'Revert current edit',description:'Discard the edit draft and show the current underlying value.'},
 {id:'first',label:'Jump to first',description:'Select the first list entry or focusable control.'},
 {id:'last',label:'Jump to last',description:'Select the last list entry or focusable control.'},
 {id:'machine_controls',label:'Machine controls',description:'Open controls; opening the screen does not operate the machine.'},
 {id:'brightness',label:'Brightness adjustment',description:'Open the display brightness controls.'},
 {id:'brightness_presets',label:'Cycle brightness presets',description:'Choose the next configured display brightness.'},
 {id:'run_macro',label:'Run chosen macro',description:'Run configured actions through the normal permission and confirmation checks.'},
];

/** Merge each role separately so one override does not erase the other default gestures. */
export function effective_gesture_bindings(configuration:GestureConfiguration,has_back:boolean):GestureBindings {
 const defaults=default_gesture_bindings(has_back),result:GestureBindings={};
 for(const button of new Set([...Object.keys(defaults),...Object.keys(configuration.bindings)]) as Set<PressButton>)result[button]={...defaults[button],...configuration.bindings[button]};
 return result;
}
export function gesture_action_label(action:GestureAction):string {
 const label=GESTURE_ACTION_CATALOGUE.find(entry=>entry.id===action.kind)?.label??'Unavailable action';
 if(action.kind==='parent')return `${label} (${action.levels})`;
 if(action.kind==='open_screen')return `${label}: ${action.path}`;
 if(action.kind==='run_macro')return `${label}: ${action.macro_id}`;
 if(action.kind==='increment')return `${label}: ${action.value}`;
 if(action.kind==='reorder'&&action.operation!=='open')return action.operation==='select'?`Select ${action.id}`:`Reorder ${action.operation.replace('_',' ')}`;
 return label;
}
/** A bounded presentation projection. No callback or executable preview is included. */
export function gesture_help_entries(configuration:GestureConfiguration,has_back:boolean,names:Partial<Record<PressButton,string>>={}):readonly {id:string;button:PressButton;gesture:'long'|'double'|'triple';label:string;action_label:string;action:GestureAction}[] {
 const bindings=effective_gesture_bindings(configuration,has_back);
 const labels:Record<PressButton,string>={enter:'Enter / Select',next:'Next',back:'Back',previous:'Previous',up:'Up',down:'Down',left:'Left',right:'Right',...names};
 const entries=[];
 for(const button of ['enter','next','back','previous','up','down','left','right'] as const)for(const gesture of ['long','double','triple'] as const){
  const action=bindings[button]?.[gesture];if(action)entries.push({id:`${button}-${gesture}`,button,gesture,label:`${labels[button]} ${gesture==='long'?'long press':gesture==='double'?'double click':'triple click'}`,action_label:gesture_action_label(action),action});
 }
 return entries;
}
