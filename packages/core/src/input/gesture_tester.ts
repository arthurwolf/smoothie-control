import type {ButtonTransition,GestureAction,GestureConfiguration,RecognizedPress} from '@smoothie-control/contracts';
import {PressRecognizer,validate_gesture_configuration} from './press_recognizer';
import {effective_gesture_bindings,gesture_action_label} from './gesture_catalogue';
export interface GesturePreview extends RecognizedPress {readonly action:GestureAction;readonly action_label:string}
/** A diagnostic sandbox: only returns descriptions. It owns no runtime, machine or action executor. */
export class GestureTester {
 private recognizer:PressRecognizer;
 private configuration:GestureConfiguration;
 private previews:GesturePreview[]=[];
 constructor(configuration:GestureConfiguration,private readonly has_back:boolean){
  if(!validate_gesture_configuration(configuration))throw new Error('Invalid gesture tester configuration');
  this.configuration=structuredClone(configuration);this.recognizer=new PressRecognizer(configuration);
 }
 configure(configuration:GestureConfiguration):boolean {
  if(!validate_gesture_configuration(configuration))return false;
  this.recognizer.cancel();this.configuration=structuredClone(configuration);this.recognizer=new PressRecognizer(configuration);return true;
 }
 feed(transition:ButtonTransition):void {this.record(this.recognizer.feed(transition));}
 tick(timestamp:number):void {this.record(this.recognizer.tick(timestamp));}
 deadline():number|undefined {return this.recognizer.deadline();}
 cancel():void {this.recognizer.cancel();}
 clear():void {this.cancel();this.previews=[];}
 snapshot():readonly GesturePreview[] {return structuredClone(this.previews);}
 private record(presses:readonly RecognizedPress[]):void {
  const bindings=effective_gesture_bindings(this.configuration,this.has_back);
  for(const press of presses){
   // Singles describe their ordinary behavior and are never dispatched by the tester.
   const action:GestureAction=press.gesture==='single'?{kind:'none'}:bindings[press.button]?.[press.gesture]??{kind:'none'};
   this.previews.push({...press,action:structuredClone(action),action_label:press.gesture==='single'?'Ordinary single press':gesture_action_label(action)});
  }
  if(this.previews.length>16)this.previews.splice(0,this.previews.length-16);
 }
}
