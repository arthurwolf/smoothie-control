import type {RoundLayout} from '@smoothie-control/contracts';
export interface RoundLayoutOption { readonly id:string;readonly label:string;readonly detail:string;readonly layout:RoundLayout; }
/** Selectable ways of placing content on a round display; each id is also the `round` URL parameter. */
export const ROUND_LAYOUTS:readonly RoundLayoutOption[]=[
 {id:'square',label:'Safe square',detail:'Content fills the largest square inside the circle (previous behaviour).',layout:{kind:'safe_square'}},
 {id:'fractal-1',label:'Corner floats ×1',detail:'A diameter-sized square with one float in each corner; rows flow around them (cross shape).',layout:{kind:'fractal',depth:1}},
 {id:'fractal-2',label:'Fractal floats ×2',detail:'Corner floats plus a second ring of floats in the corners they leave.',layout:{kind:'fractal',depth:2}},
 {id:'fractal-3',label:'Fractal floats ×3',detail:'Three levels of corner floats approximate the circle as a fine staircase.',layout:{kind:'fractal',depth:3}},
 {id:'fractal-4',label:'Fractal floats ×4',detail:'Four levels of corner floats; the staircase is nearly indistinguishable from the circle.',layout:{kind:'fractal',depth:4}},
 {id:'chord',label:'Exact chords',detail:'Every row uses the exact width of the circle at its height (no quantisation).',layout:{kind:'chord'}},
];
export const DEFAULT_ROUND_LAYOUT=ROUND_LAYOUTS[5]!;
