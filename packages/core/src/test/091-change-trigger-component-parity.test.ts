import {expect,it} from "bun:test";
import type {JsonValue} from "@smoothie-control/contracts";
interface ComponentFixture {expected:JsonValue}
// The browser runs this same C++ engine as Wasm; the runtime parity tests check native against Wasm.
it("matches component trigger IDs, expression substitution and isolated state of the compiled C++ engine against the fixture",async()=>{
 const executable=process.env.SC_NATIVE_TEST;if(!executable)throw new Error("Use the remote native qualification route");const root=new URL("../../../../",import.meta.url).pathname;
 const fixture=await Bun.file(`${root}contracts/fixtures/change-trigger-component-v0.1.json`).json() as ComponentFixture;
 const child=Bun.spawn([executable,root,"--trigger-component-trace"],{stdout:"pipe",stderr:"pipe"});const [out,error,exit]=await Promise.all([new Response(child.stdout).text(),new Response(child.stderr).text(),child.exited]);expect(error).toBe("");expect(exit).toBe(0);expect(JSON.parse(out)).toEqual(fixture.expected);
});
