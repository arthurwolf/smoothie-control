import { describe, expect, test } from 'bun:test';
import vm from 'node:vm';
import { readFileSync } from 'node:fs';
const base = import.meta.dir + '/';
const context: Record<string, unknown> = {window:{}};
vm.runInNewContext(readFileSync(base+'refinement-pin-data.js','utf8'),context);
const data = (context.window as Record<string, any>).RefinementPinData;
describe('Prime2660 connection identities and GPIO eligibility',()=>{
 test('retains all board connector geometry, human names and exact source provenance',()=>{
  expect(data.connectors.length).toBe(45);
  expect(data.sources.every((source: any)=>/^[a-f0-9]{64}$/.test(source.sha256))).toBe(true);
  expect(data.connectors.find((c:any)=>c.ref==='J33').name).toContain('Gadgeteer');
  expect(data.connectors.find((c:any)=>c.ref==='J24').name).toContain('endstop');
 });
 test('never exposes motor coils, ground or voltage rails as GPIO',()=>{
  for(const c of data.connectors)for(const pin of c.signals){
   expect(/COIL|^GND$|^\/?(?:3V3|5V|VMOT|VFET)/.test(pin.net)).toBe(false);
   expect(pin.gpio).toMatch(/^P[A-K](?:[0-9]|1[0-5])$/);
  }
  for(const ref of ['J5','J6','J7','J8','J9','J10','J11','J12'])expect(data.connectors.find((c:any)=>c.ref===ref).signals).toHaveLength(0);
 });
 test('distinguishes buffered input GPIO from terminal net and retains trace evidence',()=>{
  const signal=data.connectors.find((c:any)=>c.ref==='J24').signals[0];
  expect(signal.gpio).toBeDefined(); expect(signal.path.length).toBeGreaterThan(0);
 });
 test('metadata fixture is explicitly qualified and linked by GPIO',()=>{
  expect(data.metadata_qualification).toContain('fixture');
  expect(data.pins.PG0.assignment).toContain('Motor A');
 });
});
