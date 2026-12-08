import type { InputEvent, Result, ScError } from '@smoothie-control/contracts';
import { boundary_error } from '../result';
/** Optional, focus-owned joystick input. Hidden/disposed surfaces stop sampling. */
export class GamepadAdapter {
 private frame?:number;private active=false;private disposed=false;private last_emit=0;private pressed=false;private button_armed=false;private last_x=0;private last_y=0;
 constructor(private readonly window:Window,private readonly get_gamepads:()=>readonly (Gamepad|null)[],private readonly now_ms:()=>number,private readonly emit:(event:InputEvent)=>Result<void>,private readonly can_input:()=>boolean,private readonly report:(error:ScError)=>void){this.window.addEventListener?.('gamepadconnected',this.on_connection);this.window.addEventListener?.('gamepaddisconnected',this.on_connection);}
 /** The Gamepad API has no axis events, so sampling needs a frame loop, but only while a pad is attached: an idle page must not run a 60 Hz loop. */
 private readonly on_connection=():void=>{this.arm();};
 private has_pad():boolean{return this.get_gamepads().some(value=>value?.connected);}
 set_active(active:boolean):void{this.active=active;if(!active){if(this.frame!==undefined)this.window.cancelAnimationFrame(this.frame);this.frame=undefined;this.reset();return;}this.arm();}
 private reset():void{if(this.pressed||this.last_x||this.last_y)this.emit({kind:'joystick',x:0,y:0,pressed:false,source:'joystick',timestamp:this.now_ms(),repeat:false});this.pressed=false;this.button_armed=false;this.last_x=0;this.last_y=0;}
 private arm():void{if(this.disposed||!this.active||this.frame!==undefined||!this.has_pad())return;this.frame=this.window.requestAnimationFrame(()=>{this.frame=undefined;try{this.sample();}catch(error){this.report(boundary_error(error,'Read optional gamepad input'));this.set_active(false);}this.arm();});}
 private sample():void{
  if(!this.can_input()){this.reset();return;}
  const gamepad=this.get_gamepads().find(value=>value?.connected);if(!gamepad){this.reset();return;}
  const now=this.now_ms(),x=direction(gamepad.axes[0]??0),y=direction(gamepad.axes[1]??0);
  const button_down=gamepad.buttons[0]?.pressed??false;
  // Focus changes must never turn a held button into a fresh activation.
  if(!button_down)this.button_armed=true;
  const pressed=this.button_armed&&button_down;
  const changed=pressed!==this.pressed||x!==this.last_x||y!==this.last_y;
  const base={source:'joystick' as const,timestamp:now,repeat:false};
  if(changed){this.emit({...base,kind:'joystick',x,y,pressed});this.last_emit=now;}
  else if((x||y)&&now-this.last_emit>=150){this.emit({...base,kind:(Math.abs(y)>=Math.abs(x)?y:x)>0?'focus_next':'focus_previous',repeat:true});this.last_emit=now;}
  this.pressed=pressed;this.last_x=x;this.last_y=y;
 }
 dispose():void{this.set_active(false);this.disposed=true;this.window.removeEventListener?.('gamepadconnected',this.on_connection);this.window.removeEventListener?.('gamepaddisconnected',this.on_connection);}
}
function direction(value:number):number{return Number.isFinite(value)&&Math.abs(value)>0.5?Math.sign(value):0;}
