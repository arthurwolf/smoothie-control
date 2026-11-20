import {expect,it} from 'bun:test';
import {DEFAULT_LIMITS} from '@smoothie-control/contracts';
import {decode_interface_metadata,decode_screen_value,valid_interface_settings as valid_decoded} from '../index.ts';
import type {JsonValue} from '@smoothie-control/contracts';
/** The engine checks screens it decoded itself; a screen the engine rejects is not a valid Settings screen either. */
const valid_interface_settings=(screen:unknown):boolean=>{const decoded=decode_screen_value(screen as JsonValue,DEFAULT_LIMITS);return decoded.ok&&valid_decoded(decoded.value);};
const bytes=(value:unknown)=>new TextEncoder().encode(JSON.stringify(value));
const valid={schema_version:'0.1' as const,id:'custom-panel',title:'Workshop panel',description:'A custom interface installed on SD.'};
it('should decode metadata independently from executable package manifests',()=>{expect(decode_interface_metadata(bytes(valid),'custom-panel',DEFAULT_LIMITS)).toEqual({ok:true,value:valid});});
it('should reject unsafe ids, mismatches, missing descriptions and oversized text',()=>{for(const value of [{...valid,id:'../x'},{...valid,id:'Custom'},{...valid,id:'different'},{...valid,description:''},{...valid,title:'é'.repeat(41)},{...valid,description:'x'.repeat(241)},{...valid,schema_version:'9'}])expect(decode_interface_metadata(bytes(value),'custom-panel',DEFAULT_LIMITS).ok).toBe(false);});

it('should require a real unconditional selector button in every Settings geometry',()=>{
 const button={kind:'button' as const,id:'selector',events:{activate:[{kind:'navigate' as const,target:'shared/device-v1/responsive/interfaces.yaml',mode:'push' as const}]}};
 const screen={schema_version:'0.1' as const,id:'settings',root:button};
 expect(valid_interface_settings(screen)).toBe(true);
 expect(valid_interface_settings({...screen,root:{...button,visible_when:'true'}})).toBe(false);
 expect(valid_interface_settings({...screen,root:{...button,bindings:{visible:'false'}}})).toBe(false);
 expect(valid_interface_settings({...screen,root:{...button,bindings:{enabled:'true'}}})).toBe(false);
 expect(valid_interface_settings({...screen,root:{kind:'container',id:'guard',enabled_when:'false',children:[button]}})).toBe(false);
 expect(valid_interface_settings({...screen,root:{...button,events:{activate:[{...button.events.activate[0]!,if:'true'}]}}})).toBe(false);
 expect(valid_interface_settings({...screen,variants:[{root:{kind:'text',id:'inert',text:'shared/device-v1/responsive/interfaces.yaml'}}]})).toBe(false);
 expect(valid_interface_settings({...screen,root:{...button,events:{activate:[{kind:'back'},...button.events.activate]}}})).toBe(false);
});
