import {expect,it} from "bun:test";
import {readFileSync} from "node:fs";
import type {JsonValue} from "@smoothie-control/contracts";
interface TraceRow {label:string;screen:Record<string,JsonValue>;diagnostics:string[]}
interface TraceCase {name:string;expected:TraceRow[]}
// The browser runs this same C++ engine as Wasm; the runtime parity tests check native against Wasm.
it("qualifies authored trigger traces of the compiled C++ engine against explicit expectations",async()=>{
 const executable=process.env.SC_NATIVE_TEST;if(!executable)throw new Error("Use the remote native/core/qualification/run.sh route");
 const root=new URL("../../../../",import.meta.url).pathname;
 const fixture=JSON.parse(readFileSync(`${root}/contracts/fixtures/change-triggers-v0.1.json`,"utf8")) as {cases:TraceCase[]};
 const expected=fixture.cases.map(test=>({name:test.name,steps:test.expected}));
 const child=Bun.spawn([executable,root,"--trigger-trace"],{stdout:"pipe",stderr:"pipe"});const [output,error,exit]=await Promise.all([new Response(child.stdout).text(),new Response(child.stderr).text(),child.exited]);expect(error).toBe("");expect(exit).toBe(0);expect(JSON.parse(output)).toEqual(expected);
},60000);
