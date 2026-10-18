import type {ComponentOrigin,NodeStyle,ThemePartStyle,ThemeTokens} from "@smoothie-control/contracts";
import {format_hex,parse_hex} from "../state/binding_functions.ts";
/**
 * Style resolution for library components (components-v0.1 section 6). Order for one part property:
 * node style > theme.components.<kind>.<part>(.variants.<variant>) > registry part default > core colors.
 * Optional color tokens fall back through fixed token chains (no color arithmetic), so every theme works unchanged.
 */
export const DERIVED_COLORS:Readonly<Record<string,readonly string[]>>=Object.freeze({
 surface_variant:["raised","surface"],outline:["border","foreground"],on_accent:["background"],success:["accent"],warning:["accent"],info:["accent"],heat_cold:["info","accent"],heat_hot:["error"],
 grid:["border","outline"],axis_x:["error"],axis_y:["success","accent"],axis_z:["info","accent"],axis_e:["warning","accent"],overlay:["surface"],scrim:["background"],
 border:["foreground"],raised:["surface"],muted:["disabled"],focus:["accent"],danger_surface:["surface"],diagram:["accent"],
});
/** Theme token (with derived fallbacks) to its color text, or undefined. Values are returned exactly as the theme spells them. */
export function theme_color(theme:ThemeTokens,name:string,depth=0):string|undefined{
 if(depth>6)return undefined;if(Object.hasOwn(theme.colors,name))return theme.colors[name];
 for(const next of DERIVED_COLORS[name]??[]){const c=theme_color(theme,next,depth+1);if(c!==undefined)return c;}
 return name==="transparent"?"#00000000":undefined;
}
/** Token or literal to the color renderers receive; unknown spellings pass through unchanged. */
export function resolve_color(theme:ThemeTokens,text:string):string{return theme_color(theme,text)??text;}
/** Fold an opacity factor into a #rrggbb[aa] color; non-hex colors are returned unchanged. */
export function with_alpha(color:string,alpha:number):string{if(alpha>=1)return color;const p=parse_hex(color);if(!p)return color;const u=alpha<0?0:alpha;return format_hex({...p,a:Math.floor(p.a*u+0.5)});}
const merge=(a:Omit<ThemePartStyle,"variants">|undefined,b:Omit<ThemePartStyle,"variants">|undefined):Omit<ThemePartStyle,"variants">=>({...a,...b});
/** Registry default < theme part < theme variant, tokens unresolved. */
export function part_style(origin:ComponentOrigin|undefined,theme:ThemeTokens,part?:string):Omit<ThemePartStyle,"variants">{
 if(!origin)return {};const name=part??origin.part;const themed=theme.components?.[origin.kind]?.[name];
 const {variants,...themed_plain}=themed??{};let style=merge(origin.parts?.[name],themed?themed_plain:undefined);
 if(origin.variant!==undefined&&variants?.[origin.variant])style=merge(style,variants[origin.variant]);
 return style;
}
const token_number=(group:Readonly<Record<string,number>>,value:number|string|undefined):number|undefined=>typeof value==="number"?value:value===undefined?undefined:group[value];
/** The component part style as concrete NodeStyle fields (colors stay tokens; widths/radii become pixels). */
export function node_style_for_part(origin:ComponentOrigin,theme:ThemeTokens):NodeStyle{
 const s=part_style(origin,theme);const border_width=token_number(theme.borders,s.border_width),radius=token_number(theme.radii,s.radius);
 return {...(s.foreground!==undefined?{foreground:s.foreground}:{}),...(s.background!==undefined?{background:s.background}:{}),...(s.border_color!==undefined?{border_color:s.border_color}:{}),...(border_width!==undefined?{border_width}:{}),...(radius!==undefined?{radius}:{}),...(s.text_role!==undefined?{text_role:s.text_role}:{}),...(s.opacity!==undefined?{opacity:s.opacity}:{})};
}
/** `part:<name>[.<property>]` canvas color reference. Property defaults to foreground. */
export function part_color(origin:ComponentOrigin|undefined,theme:ThemeTokens,reference:string):string|undefined{
 const [name,property="foreground"]=reference.slice(5).split(".");if(!origin||!name||!["background","foreground","border_color"].includes(property))return undefined;
 const token=part_style(origin,theme,name)[property as "background"|"foreground"|"border_color"];return token===undefined?undefined:resolve_color(theme,token);
}
