// External
import { describe, expect, it } from "bun:test";
// Ours
import { DEFAULT_LIMITS } from "@smoothie-control/contracts";
import { read_restricted_yaml, decode_screen } from "../index.ts";
import { encode, screen } from "./runtime_helpers.ts";

describe("bounded data",()=>{
 it("should reject raw document bytes before parsing when the configured byte ceiling is exceeded",()=>{const result=read_restricted_yaml(encode("a: 123"),{...DEFAULT_LIMITS,max_document_bytes:3});expect(result.ok).toBe(false);if(!result.ok)expect(result.error.code).toBe("limit_exceeded");});
 it("should reject nested collections before crossing the configured depth",()=>{const result=read_restricted_yaml(encode("[[[[1]]]]"),{...DEFAULT_LIMITS,max_depth:2});expect(result.ok).toBe(false);if(!result.ok)expect(result.error.code).toBe("limit_exceeded");});
 it("should bound node totals across all selectable screen roots",()=>{const definition=screen("budget",[{id:"one",kind:"text"}],{variants:[{root:{id:"other",kind:"container",children:[{id:"two",kind:"text"}]}}]});expect(decode_screen(encode(JSON.stringify(definition)),{...DEFAULT_LIMITS,max_nodes:3}).ok).toBe(false);});
});
