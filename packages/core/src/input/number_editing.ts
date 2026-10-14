import {failure,success,type NodeDefinition,type Result} from "@smoothie-control/contracts";
/** Full decimal drafts may be temporarily incomplete; only activation parses them. */
export function commit_number(text:string,node:NodeDefinition):Result<number>{
 if(!/^-?(?:0|[1-9][0-9]*)(?:\.[0-9]+)?(?:[eE][+-]?[0-9]+)?$/.test(text))return failure("invalid_input","Numeric draft is not a complete decimal");
 const value=Number(text);if(!Number.isFinite(value)||value===0&&/[1-9]/u.test(text.split(/[eE]/u)[0]??"")||Math.abs(value)>9007199254740991||value<(node.min??-16777216)||value>(node.max??16777216))return failure("invalid_input","Numeric draft is outside the control range");
 const step=node.step??1,base=node.min??0,units=(value-base)/step;if(!Number.isFinite(units)||Math.abs(units-Math.round(units))>1e-9*Math.max(1,Math.abs(units)))return failure("invalid_input","Numeric draft is not aligned to the control step");
 return success(value);
}
