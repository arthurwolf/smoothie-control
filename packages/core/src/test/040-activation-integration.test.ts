// External
import { describe, expect, it } from "bun:test";
// Ours
import { DEFAULT_LIMITS, failure, success, type PackageEffect, type PackageEvent } from "@smoothie-control/contracts";
import { create_package_coordinator } from "../index.ts";
import { encode, required } from "./runtime_helpers.ts";

const fixture=await Bun.file(new URL("../../../../contracts/fixtures/activation-v0.1.json",import.meta.url)).json() as {document:string;manifest:string};
const manifest=JSON.parse(fixture.manifest) as {files:{path:string;byte_length:number;sha256:string}[]};
const file=required(manifest.files[0]?success(manifest.files[0]):failure("fixture_metadata","Missing activation fixture metadata"));
const key={session_id:1,request_id:1};
/** Observe only public activation effects, with a monotonic explicit clock. */
function coordinator() {const service=required(create_package_coordinator({limits:{...DEFAULT_LIMITS,request_timeout_ms:5},available_capabilities:[]}));let time=0;return {service,send:(event:PackageEvent extends infer E?E extends PackageEvent?Omit<E,"now_ms">:never:never,elapsed=1)=>required(service.dispatch({...event,now_ms:time+=elapsed} as PackageEvent))};}
function inspected() {return {kind:"file_inspected" as const,key,path:file.path,byte_length:file.byte_length,sha256:file.sha256,document_bytes:encode(fixture.document)};}
function completion(effects:readonly PackageEffect[]) {return effects.find(effect=>effect.kind==="activation_completed");}
describe("package activation transactions",()=>{
 it("should publish a validated plan and complete only after durable publication succeeds",()=>{
  const c=coordinator();const staging=c.send({kind:"begin",key,revision:"r1",manifest_bytes:encode(fixture.manifest)});expect(staging).toHaveLength(1);expect(staging[0]?.kind).toBe("inspect_file");
  const validated=c.send(inspected());const publish=validated.find(effect=>effect.kind==="publish");expect(publish?.kind).toBe("publish");expect(completion(validated)).toBeUndefined();
  const terminal=completion(c.send({kind:"publication_result",key,result:success(undefined)}));expect(terminal?.kind==="activation_completed"&&terminal.result.ok&&terminal.result.value.revision).toBe("r1");
 });
 it("should retain the previous active revision when publication of a replacement fails",()=>{
  const c=coordinator();c.send({kind:"begin",key,revision:"r1",manifest_bytes:encode(fixture.manifest)});c.send(inspected());c.send({kind:"publication_result",key,result:success(undefined)});
  const replacement={session_id:1,request_id:2};c.send({kind:"begin",key:replacement,revision:"r2",manifest_bytes:encode(fixture.manifest)});c.send({...inspected(),key:replacement});c.send({kind:"publication_result",key:replacement,result:failure("fixture_storage","Publication failed")});
  const next={session_id:1,request_id:3};c.send({kind:"begin",key:next,revision:"r3",manifest_bytes:encode(fixture.manifest)});const effects=c.send({...inspected(),key:next});const publish=effects.find(effect=>effect.kind==="publish");expect(publish?.kind==="publish"&&publish.plan.previous_revision).toBe("r1");
 });
 it("should reject inspected document bytes that do not match the declared digest",()=>{
  const c=coordinator();c.send({kind:"begin",key,revision:"r1",manifest_bytes:encode(fixture.manifest)});const changed=encode(fixture.document.replace("activation_fixture","activation_fixturE"));const terminal=completion(c.send({...inspected(),document_bytes:changed}));expect(terminal?.kind==="activation_completed"&&!terminal.result.ok&&terminal.result.error.code).toBe("integrity_mismatch");
 });
 it("should fail a duplicate inspection without publishing or replacing active state",()=>{
  const c=coordinator();c.send({kind:"begin",key,revision:"r1",manifest_bytes:encode(fixture.manifest)});c.send(inspected());const effects=c.send(inspected());expect(effects.some(effect=>effect.kind==="publish")).toBe(false);const terminal=completion(effects);expect(terminal?.kind==="activation_completed"&&!terminal.result.ok&&terminal.result.error.code).toBe("integrity_mismatch");
 });
 it("should require verified publication readback before recovery may select a revision",()=>{
  const c=coordinator();c.send({kind:"recover",key,revision:"r1",manifest_bytes:encode(fixture.manifest),publication_verified:false});const terminal=completion(c.send(inspected()));expect(terminal?.kind==="activation_completed"&&!terminal.result.ok&&terminal.result.error.code).toBe("recovery_unverified");
 });
 it("should recover a fully re-inspected durable revision without publishing it again",()=>{
  const c=coordinator();c.send({kind:"recover",key,revision:"r1",manifest_bytes:encode(fixture.manifest),publication_verified:true});const effects=c.send(inspected());expect(effects.some(effect=>effect.kind==="publish")).toBe(false);const terminal=completion(effects);expect(terminal?.kind==="activation_completed"&&terminal.result.ok&&terminal.result.value.revision).toBe("r1");
 });
 it("should terminate a timed-out activation and permit a new candidate",()=>{
  const c=coordinator();c.send({kind:"begin",key,revision:"r1",manifest_bytes:encode(fixture.manifest)});const terminal=completion(c.send({kind:"tick"},5));expect(terminal?.kind==="activation_completed"&&!terminal.result.ok&&terminal.result.error.code).toBe("timeout");expect(c.send({kind:"begin",key:{session_id:1,request_id:2},revision:"r2",manifest_bytes:encode(fixture.manifest)})[0]?.kind).toBe("inspect_file");
 });
 it("should leave the pending candidate intact when an unrelated stale inspection arrives",()=>{
  const c=coordinator();c.send({kind:"begin",key,revision:"r1",manifest_bytes:encode(fixture.manifest)});expect(c.send({...inspected(),key:{session_id:2,request_id:1}})[0]?.kind).toBe("diagnostic");expect(c.send(inspected()).some(effect=>effect.kind==="publish")).toBe(true);
 });
 it("should abort local activation on shutdown and reject later work",()=>{
  const c=coordinator();c.send({kind:"begin",key,revision:"r1",manifest_bytes:encode(fixture.manifest)});const terminal=completion(c.send({kind:"shutdown"}));expect(terminal?.kind==="activation_completed"&&!terminal.result.ok&&terminal.result.error.code).toBe("shutdown");expect(c.service.dispatch({kind:"tick",now_ms:3}).ok).toBe(false);
 });
});
