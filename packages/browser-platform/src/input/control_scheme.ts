import type { ControlScheme, InputEvent, GestureAction, GestureConfiguration, PressButton, RecognizedPress } from '@smoothie-control/contracts';
import { PressRecognizer, default_gesture_bindings, validate_gesture_configuration } from '@smoothie-control/core';

/**
 * Host side of contracts/spec/controls-and-indicators-v0.1.md section 2.
 * The engine only defines events; this module translates simulated hardware (keyboard keys and the
 * on-screen controls card) into them. It is DOM-free so the mapping and the two-button chord are unit tested.
 */

/** Logical buttons of the three simulated control schemes. */
export type ControlButton = 'up' | 'down' | 'left' | 'right' | 'ccw' | 'cw' | 'next' | 'click' | 'back';

/** Schemes that have physical controls; `none` means touch/pointer only. */
export type ActiveControlScheme = Exclude<ControlScheme, 'none'>;

/** Buttons shown on the card per scheme (two_button has no Back key: Next + Click together is Back). */
export const SCHEME_BUTTONS: Readonly<Record<ActiveControlScheme, readonly ControlButton[]>> = {
 encoder: ['ccw', 'cw', 'click', 'back'],
 cross: ['up', 'left', 'right', 'down', 'click', 'back'],
 two_button: ['next', 'click'],
};

/** Keyboard shortcut text shown on each on-screen key. */
export const BUTTON_SHORTCUTS: Readonly<Record<ActiveControlScheme, Readonly<Partial<Record<ControlButton, string>>>>> = {
 encoder: { ccw: '↑', cw: '↓', click: 'Space', back: 'Esc' },
 cross: { up: '↑', down: '↓', left: '←', right: '→', click: 'Space', back: 'Esc' },
 two_button: { next: '← ↑ → ↓', click: 'Space' },
};

export const ARROW_DIRECTION: Readonly<Partial<Record<string, 'up' | 'down' | 'left' | 'right'>>> = { ArrowUp: 'up', ArrowDown: 'down', ArrowLeft: 'left', ArrowRight: 'right' };

/** True for the schemes that own the keyboard (everything except `none`). */
export function is_active_scheme(scheme: ControlScheme): scheme is ActiveControlScheme { return scheme !== 'none'; }

/**
 * Logical button a `KeyboardEvent.key` stands for in a scheme, or undefined when the key is not a control key.
 * Encoder ignores ArrowLeft/ArrowRight (undefined), so the legacy scene behaviour for them is untouched.
 * Backspace/Escape are Back in every scheme; in two_button the card shows no Back key but Escape still works.
 */
export function button_for_key(scheme: ControlScheme, key: string): ControlButton | undefined {
 if (!is_active_scheme(scheme)) return undefined;
 if (key === ' ' || key === 'Spacebar' || key === 'Enter') return 'click';
 if (key === 'Backspace' || key === 'Escape') return 'back';
 const direction = ARROW_DIRECTION[key];
 if (!direction) return undefined;
 if (scheme === 'cross') return direction;
 if (scheme === 'two_button') return 'next';
 if (direction === 'up') return 'ccw';
 if (direction === 'down') return 'cw';
 return undefined;
}

/** True for the buttons that may auto-repeat while held (navigation); Click and Back fire once per press. */
function is_repeatable(button: ControlButton): boolean { return button !== 'click' && button !== 'back'; }

/** Where a press came from; selects the `InputSource` of the produced event. */
export type ControlOrigin = 'keyboard' | 'pointer';

/** Engine event a logical button produces. `next` is only used for the two_button single press and its release. */
export function event_for_button(scheme: ActiveControlScheme, button: ControlButton, origin: ControlOrigin, timestamp: number, repeat = false): InputEvent | undefined {
 const base = { timestamp, repeat };
 const hardware = origin === 'keyboard' ? 'keyboard' as const : 'button' as const;
 switch (button) {
  case 'up': case 'down': case 'left': case 'right': return scheme === 'cross' ? { ...base, source: 'button', kind: 'focus_move', direction: button } : undefined;
  case 'cw': return scheme === 'encoder' ? { ...base, source: 'encoder', kind: 'focus_next' } : undefined;
  case 'ccw': return scheme === 'encoder' ? { ...base, source: 'encoder', kind: 'focus_previous' } : undefined;
  case 'next': return scheme === 'two_button' ? { ...base, source: 'button', kind: 'focus_next' } : undefined;
  case 'click': return { ...base, source: hardware, kind: 'activate' };
  case 'back': return { ...base, source: hardware, kind: 'back' };
 }
}

/** Callbacks for {@link ControlsInput}. */
export interface ControlsInputConfig {
 readonly emit: (event: InputEvent) => void;
 readonly on_gesture?:(press:RecognizedPress,action?:GestureAction)=>void;
 readonly on_deadline_change?:()=>void;
 readonly now_ms: () => number;
 /** Called whenever the set of held buttons or the chord state (the highlight state) changes. */
 readonly on_held_change?: (held: ReadonlySet<ControlButton>, chord_active: boolean) => void;
}

/**
 * Press/release state for one control scheme.
 *
 * A logical button is held while at least one physical source holds it (several arrow keys all map to Next,
 * and a key and the mouse can hold the same button), so the highlight and the chord follow logical buttons.
 *
 * cross and encoder fire on press. two_button fires its single events on RELEASE so that holding Next and
 * Click together can become `back` without a stray single event: when the second button goes down while the
 * first is held the chord fires `back` once and both buttons stay silent until every button of the chord has
 * been released. Auto-repeat of a held key is ignored for the two release-fired buttons (one event per press).
 */
export class ControlsInput {
 private scheme: ControlScheme = 'none';
 private readonly sources = new Map<ControlButton, Set<string>>();
 private readonly origins = new Map<string, ControlOrigin>();
 private chord_active = false;
 private gestures?:GestureConfiguration;
 private recognizer=new PressRecognizer();
 private readonly gesture_origins=new Map<PressButton,ControlOrigin>();

 constructor(private readonly config: ControlsInputConfig) {}

 /** Switches scheme; held buttons are dropped without events because their releases belong to the old scheme. */
 set_scheme(scheme: ControlScheme): void {
  if (scheme === this.scheme) return;
  this.scheme = scheme;
  this.release_all();
 }

 get_scheme(): ControlScheme { return this.scheme; }
 /** Enable validated extra presses; undefined restores the legacy adapter. */
 configure_gestures(value:GestureConfiguration|undefined):boolean {
  if(value!==undefined&&!validate_gesture_configuration(value))return false;
  this.release_all();this.gestures=value?structuredClone(value):undefined;
  this.recognizer.dispose();this.recognizer=new PressRecognizer(value);this.config.on_deadline_change?.();return true;
 }
 tick(timestamp:number):void {this.deliver_gestures(this.recognizer.tick(timestamp));this.config.on_deadline_change?.();}
 deadline():number|undefined {return this.gestures?this.recognizer.deadline():undefined;}
 private gesture_role(button:ControlButton):PressButton|undefined {
  if(!this.gestures)return undefined;
  return button==='click'?'enter':button==='back'?'back':button==='next'&&this.scheme==='two_button'?'next':undefined;
 }
 private deliver_gestures(presses:readonly RecognizedPress[]):void {
  if(!this.gestures||!is_active_scheme(this.scheme))return;
  const defaults=default_gesture_bindings(this.scheme!=='two_button');
  for(const press of presses){
   if(press.gesture==='single'){
    const button=press.button==='enter'?'click':press.button as ControlButton;
    const event=event_for_button(this.scheme,button,this.gesture_origins.get(press.button)??'pointer',press.timestamp);
    if(event)this.config.emit(event);this.config.on_gesture?.(press);
   }else this.config.on_gesture?.(press,this.gestures.bindings[press.button]?.[press.gesture]??defaults[press.button]?.[press.gesture]??{kind:'none'});
  }
 }
 private gesture_edge(button:ControlButton,pressed:boolean,origin:ControlOrigin):boolean {
  const role=this.gesture_role(button);if(!role)return false;
  this.gesture_origins.set(role,origin);
  this.deliver_gestures(this.recognizer.feed({button:role,pressed,timestamp:this.config.now_ms()}));
  this.config.on_deadline_change?.();return true;
 }

 /** True while a two_button chord (Back) is being held, for the card's chord indicator. */
 is_chord_active(): boolean { return this.chord_active; }

 /** Logical buttons currently held. */
 held(): ReadonlySet<ControlButton> { return new Set(this.sources.keys()); }

 /** Physical `source` presses `button`. `source` is any stable id such as a key name or `pointer:3`. */
 press(button: ControlButton, source: string, origin: ControlOrigin, repeat = false): void {
  const scheme = this.scheme;
  if (!is_active_scheme(scheme)) return;
  const holders = this.sources.get(button);
  const was_held = holders !== undefined && holders.size > 0;
  if (holders?.has(source) && !repeat) return;
  if (!holders) this.sources.set(button, new Set([source]));
  else holders.add(source);
  this.origins.set(`${button}:${source}`, origin);
  if (scheme === 'two_button' && (button === 'next' || button === 'click')) {
   if (!was_held && this.is_held('next') && this.is_held('click') && !this.chord_active) {
    this.chord_active = true;
    this.recognizer.cancel();this.config.on_deadline_change?.();
    this.emit_back_chord(origin);
   }
   if (!was_held) {this.notify();if(!this.chord_active)this.gesture_edge(button,true,origin);}
   return;
  }
  if (!was_held) this.notify();
  if (repeat && !is_repeatable(button)) return;
  if (was_held && !repeat) return;
  if(!repeat&&this.gesture_edge(button,true,origin))return;
  this.emit_button(scheme, button, origin, repeat);
 }

 /** Physical `source` releases `button`; two_button single events fire here when no chord happened. */
 release(button: ControlButton, source: string): void {
  const holders = this.sources.get(button);
  if (!holders?.delete(source)) return;
  const origin = this.origins.get(`${button}:${source}`) ?? 'pointer';
  this.origins.delete(`${button}:${source}`);
  if (holders.size > 0) return;
  this.sources.delete(button);
  const scheme = this.scheme;
  if (is_active_scheme(scheme) && scheme === 'two_button' && (button === 'next' || button === 'click')) {
   if (this.chord_active) {
    if (!this.is_held('next') && !this.is_held('click')) this.chord_active = false;
   } else {
    if(!this.gesture_edge(button,false,origin))this.emit_button(scheme, button, origin, false);
   }
  }
  if(scheme!=='two_button'||button!=='next'&&button!=='click')this.gesture_edge(button,false,origin);
  this.notify();
 }

 /** One momentary encoder detent (dial drag or wheel): an event without holding anything. */
 detent(direction: 'cw' | 'ccw'): void {
  const scheme = this.scheme;
  if (scheme === 'encoder') this.emit_button(scheme, direction, 'pointer', false);
 }

 /** Drops every held button and the chord without sending events (blur, hidden tab, scheme change). */
 release_all(): void {
  const had_state = this.sources.size > 0 || this.chord_active;
  this.sources.clear();
  this.origins.clear();
  this.chord_active = false;
  this.recognizer.cancel();this.gesture_origins.clear();this.config.on_deadline_change?.();
  if (had_state) this.notify();
 }

 private notify(): void { this.config.on_held_change?.(this.held(), this.chord_active); }

 private is_held(button: ControlButton): boolean { return (this.sources.get(button)?.size ?? 0) > 0; }

 private emit_back_chord(origin: ControlOrigin): void {
  this.config.emit({ kind: 'back', source: origin === 'keyboard' ? 'keyboard' : 'button', timestamp: this.config.now_ms(), repeat: false });
 }

 private emit_button(scheme: ActiveControlScheme, button: ControlButton, origin: ControlOrigin, repeat: boolean): void {
  const event = event_for_button(scheme, button, origin, this.config.now_ms(), repeat);
  if (event) this.config.emit(event);
 }
}
