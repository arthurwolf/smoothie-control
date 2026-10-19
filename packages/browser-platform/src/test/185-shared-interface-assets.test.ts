import {expect, it} from 'bun:test';
import {resolve_interface_asset} from '../../../../web/src/interface_assets';

it('resolves a shared logical member independently of the calling family',()=>{
 const shared={'../../examples/shared-screens/device-v1/responsive/wifi.yaml':'/assets/common-wifi.yaml'};
 for(const family of ['printer','cnc','laser']){
  expect(resolve_interface_asset({family,path:'shared/device-v1/responsive/wifi.yaml',local:{},shared})).toEqual({ok:true,value:'/assets/common-wifi.yaml'});
 }
});

it('preserves local members and refuses missing or unsafe shared paths',()=>{
 const local={'../../examples/interface-sets/printer/home.yaml':'/assets/printer-home.yaml'};
 expect(resolve_interface_asset({family:'printer',path:'home.yaml',local,shared:{}})).toEqual({ok:true,value:'/assets/printer-home.yaml'});
 for(const path of ['../cnc/home.yaml','/shared/wifi.yaml','shared/../wifi.yaml','shared/missing.yaml']){
  expect(resolve_interface_asset({family:'printer',path,local,shared:{}}).ok).toBe(false);
 }
});

it('keeps explicit hardware geometry libraries distinct without an implicit fallback',()=>{
 const shared={
  '../../examples/shared-screens/device-v1/round/wifi.yaml':'/assets/round-wifi.yaml',
  '../../examples/shared-screens/device-v1/keypad/wifi.yaml':'/assets/keypad-wifi.yaml',
 };
 expect(resolve_interface_asset({family:'printer',path:'shared/device-v1/round/wifi.yaml',local:{},shared})).toEqual({ok:true,value:'/assets/round-wifi.yaml'});
 expect(resolve_interface_asset({family:'cnc',path:'shared/device-v1/keypad/wifi.yaml',local:{},shared})).toEqual({ok:true,value:'/assets/keypad-wifi.yaml'});
 expect(resolve_interface_asset({family:'laser',path:'shared/device-v1/unknown/wifi.yaml',local:{},shared}).ok).toBe(false);
});
