import type { Bytes } from './common';
/** A customization always names an authored screen and stable node, never a rendered array index. */
export interface ScreenCustomization {
 readonly screen_id:string;
 readonly node_id:string;
 /** Omitted selects the base root; variants use their authored zero-based index. */
 readonly variant?:number;
 readonly change:{readonly kind:'increment';readonly step:number}|{readonly kind:'reorder';readonly ids:readonly string[]};
}
export interface ScreenCustomizationResult {
 readonly bytes:Bytes;
 readonly changed:boolean;
 readonly target_pointer:string;
}
