// Synthetic guest for SDK qualification; no product screen or real machine data.
import { Application, Json, Terminal, set_application, sc_init as sdk_init, state_get, state_set, back, dialog_open, dialog_close, machine_request, sound_tone, asset_read, scene_present, finish, has_capability } from '../assembly/index';
export { sc_abi_version, sc_alloc, sc_free, sc_on_event, sc_shutdown } from '../assembly/index';
let completions:u32=0,failures:u32=0,retired:u32=0,invalid_results:u32=0;
class FixtureApplication extends Application {
 initialize(_initialization:Json):i32 {
  if(state_get('fixture')<=0||state_set('fixture',Json.num(42))<=0||back()<=0)return -10;
  const dialog=Json.map().set('id',Json.str('fixture')).set('text',Json.str('Fixture')).set('choices',Json.list([Json.map().set('id',Json.str('ok')).set('label',Json.str('OK'))])).set('cancelable',Json.bool(true));
  if(dialog_open(dialog)<=0||dialog_close('fixture')<=0)return -10;
  if(machine_request(Json.map().set('kind',Json.str('refresh_status')))<=0||sound_tone(440,20)<=0||asset_read('assets/fixture.txt',5,8,true)<=0)return -10;
  const screen=Json.map().set('schema_version',Json.str('0.1')).set('id',Json.str('fixture')).set('root',Json.map().set('id',Json.str('root')).set('kind',Json.str('container')));
  if(scene_present(screen)<=0)return -10;
  return finish()>0?0:-10;
 }
 event(_event:Json):i32 { return 0; }
 completed(result:Terminal):void {
  completions++;
  if(result.status<0){failures++;retired++;}
  else if(!result.is_success()){failures++;if(result.error()===null)invalid_results++;}
 }
 shutdown():i32 { return 0; }
}
export function sc_init(ptr:u32,len:u32):i32 { set_application(new FixtureApplication()); return sdk_init(ptr,len); }
export function fixture_completions():u32 { return completions; }
export function fixture_failures():u32 { return failures; }
export function fixture_retired():u32 { return retired; }
export function fixture_invalid_results():u32 { return invalid_results; }
export function fixture_has_state():i32 { return has_capability('state')?1:0; }
