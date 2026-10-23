// External
import { describe, expect, it } from "bun:test";
// Ours
import { DEFAULT_LIMITS } from "@smoothie-control/contracts";
import { read_restricted_yaml, decode_screen, parse_binding } from "../index.ts";
import { StateStore } from "../state/state_store.ts";
import { evaluate_binding } from "../state/binding_evaluator.ts";
import { edit_text } from "../input/text_editing.ts";
import { encode, required, screen } from "./runtime_helpers.ts";

describe("bounded data and editing",()=>{
 it("should reject raw document bytes before parsing when the configured byte ceiling is exceeded",()=>{const result=read_restricted_yaml(encode("a: 123"),{...DEFAULT_LIMITS,max_document_bytes:3});expect(result.ok).toBe(false);if(!result.ok)expect(result.error.code).toBe("limit_exceeded");});
 it("should reject nested collections before crossing the configured depth",()=>{const result=read_restricted_yaml(encode("[[[[1]]]]"),{...DEFAULT_LIMITS,max_depth:2});expect(result.ok).toBe(false);if(!result.ok)expect(result.error.code).toBe("limit_exceeded");});
 it("should bound the node total of the screen root",()=>{const definition=screen("budget",[{id:"one",kind:"text"},{id:"two",kind:"text"}]);expect(decode_screen(encode(JSON.stringify(definition)),{...DEFAULT_LIMITS,max_nodes:2}).ok).toBe(false);expect(decode_screen(encode(JSON.stringify(definition)),{...DEFAULT_LIMITS,max_nodes:3}).ok).toBe(true);});
 it("should retain an immutable earlier state snapshot when a later write succeeds",()=>{const store=new StateStore({count:1});const before=store.snapshot();required(store.set("count",2,DEFAULT_LIMITS));expect(before.count).toBe(1);expect(store.snapshot().count).toBe(2);expect(store.revision).toBe(1);expect(required(store.set("count",2,DEFAULT_LIMITS))).toBe(false);expect(store.revision).toBe(1);});
 it("should reject an oversized merged state without changing its revision or contents",()=>{const store=new StateStore({first:"123456"});const before=store.snapshot();expect(store.set("second","123456",{...DEFAULT_LIMITS,max_document_bytes:20}).ok).toBe(false);expect(store.snapshot()).toBe(before);expect(store.revision).toBe(0);});
 it("should stop expression evaluation at the configured operation budget",()=>{const expression=required(parse_binding("1 + 2 + 3",DEFAULT_LIMITS));const value=evaluate_binding(expression,{screen:{},session:{},machine:{},capabilities:{}},{...DEFAULT_LIMITS,max_binding_operations:2});expect(value.known).toBe(false);if(!value.known)expect(value.reason.code).toBe("limit_exceeded");});
 it("should delete a whole Unicode scalar rather than half a surrogate pair",()=>{const state={committed:"A😀",draft:"A😀",composition:"",is_composing:false};const edited=required(edit_text({state,text:"",kind:"backspace",max_length:2,max_bytes:8}));expect(edited.draft).toBe("A");expect(state.draft).toBe("A😀");});
 it("should refuse commit during composition and preserve the caller's draft",()=>{const state={committed:"A",draft:"A",composition:"文",is_composing:true};expect(edit_text({state,text:"",kind:"commit",max_length:4,max_bytes:8}).ok).toBe(false);expect(state).toEqual({committed:"A",draft:"A",composition:"文",is_composing:true});});
 it("should bound combined draft and composition bytes even when scalar count is small",()=>{expect(edit_text({state:{committed:"é",draft:"é",composition:"",is_composing:true},text:"😀",kind:"composition_update",max_length:4,max_bytes:5}).ok).toBe(false);});
});
