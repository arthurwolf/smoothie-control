import {expect,it} from "bun:test";
import {DEFAULT_LIMITS,type JsonValue} from "@smoothie-control/contracts";
import {decode_screen} from "../content/screen_decoder.ts";
import {read_restricted_yaml} from "../content/yaml_reader.ts";
import {validate_schema} from "../../../../contracts/components/lib/json_schema.ts";
import {Driver,frame,required} from "./runtime_helpers.ts";
it("admits state-only trigger examples through the schema and decoder and latches/disarms via public dispatch",async()=>{
 const root=new URL("../../../../",import.meta.url);const schema=await Bun.file(new URL("contracts/schema/screen.schema.json",root)).json();
 for(const name of ["alarm-latching","disarming"]){const bytes=new Uint8Array(await Bun.file(new URL(`examples/change-triggers/${name}.yaml`,root)).arrayBuffer());const parsed=required(read_restricted_yaml(bytes,DEFAULT_LIMITS));expect(validate_schema(schema,parsed)).toEqual([]);required(decode_screen(bytes,DEFAULT_LIMITS));const d=new Driver();const path=`${name}.yaml`;const start=d.send({kind:"start",package_revision:"trigger-examples",entry_screen:path});const read=start.find(effect=>effect.kind==="read_content");if(read?.kind!=="read_content")throw new Error("Expected example content read");frame(d.send({kind:"content_loaded",key:read.key,path:read.path,bytes}));if(name==="alarm-latching"){
   const activate=()=>d.send({kind:"input",event:{kind:"activate",source:"button",timestamp:d.now+1,repeat:false}});expect(frame(activate()).nodes.some(n=>n.id==="banner")).toBe(true);
  }else{
   const snapshot={session_id:1,connection_state:"connected",machine_state:"Idle",timestamp:1,capabilities:{},axes:{X:{value:0,unit:"mm",observed_at:1,validity:"known"}},outputs:{},temperatures:{},job:{state:"idle"},alarms:[]} as const;
   d.send({kind:"machine_snapshot",snapshot});d.send({kind:"input",event:{kind:"focus",node_id:"arm",source:"platform",timestamp:d.now+1,repeat:false}});const armed=d.send({kind:"input",event:{kind:"activate",source:"button",timestamp:d.now+1,repeat:false}});expect(frame(armed).nodes.find(n=>n.id==="status")?.value).toBe(true);
   const lost=d.send({kind:"machine_snapshot",snapshot:{...snapshot,connection_state:"disconnected"}});expect(frame(lost).nodes.find(n=>n.id==="status")?.value).toBe(false);
  }
 }
 const unsafe:JsonValue={schema_version:"0.1",id:"unsafe",root:{id:"root",kind:"container"},on_change:[{id:"bad",watch:"machine.connection_state",then:[{kind:"back"}]}]};expect(validate_schema(schema,unsafe).length).toBeGreaterThan(0);
});

it("preserves trigger schema through component schema regeneration",async()=>{
 const {generate_screen_schema}=await import("../../../../contracts/components/lib/emit_schema.ts");
 const root=new URL("../../../../",import.meta.url);const schema=await Bun.file(new URL("contracts/schema/screen.schema.json",root)).json();const bundle=await Bun.file(new URL("contracts/components/registry.json",root)).json();
 expect(generate_screen_schema(schema,bundle)).toEqual(schema);
});
