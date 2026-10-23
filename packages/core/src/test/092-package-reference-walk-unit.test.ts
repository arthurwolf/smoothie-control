// External
import { describe, expect, it } from "bun:test";
// Ours
import { DEFAULT_LIMITS, type JsonValue, type PackageManifest, type ScreenDefinition } from "@smoothie-control/contracts";
import { decode_screen_value } from "../index.ts";
import { validate_package_references } from "../packages/package_validator.ts";
import { required } from "./runtime_helpers.ts";

/** A screen whose only button starts a timer; the timer's `then` list navigates to `target`. */
function screen_with_timer_navigation(id: string, target: string): ScreenDefinition {
  const document: JsonValue = {
    schema_version: "0.1",
    id,
    root: {
      id: "root",
      kind: "container",
      children: [
        {
          id: "start",
          kind: "button",
          text: "Start",
          events: {
            activate: [{ kind: "start_timer", key: "later", delay_ms: 100, then: [{ kind: "navigate", target }] }],
          },
        },
      ],
    },
  };
  return required(decode_screen_value(document, DEFAULT_LIMITS, `${id}.yaml`));
}

function manifest_listing(paths: readonly string[]): PackageManifest {
  return {
    schema_version: "0.1",
    package_id: "nested.timer",
    package_version: "1",
    entry_screen: "home.yaml",
    files: paths.map(path => ({ path, byte_length: 1, sha256: "0".repeat(64), media_type: "application/yaml" })),
  };
}

describe("package reference validation walks nested actions", () => {
  it("should reject a navigation target that is only named inside a timer then list", () => {
    const home = screen_with_timer_navigation("home", "missing.yaml");
    const result = validate_package_references({
      manifest: manifest_listing(["home.yaml"]),
      screens: new Map([["home.yaml", home]]),
      themes: new Map(),
      limits: DEFAULT_LIMITS,
    });
    expect(!result.ok && result.error.code).toBe("missing_file");
  });

  it("should accept a timer then navigation to a validated listed screen", () => {
    const home = screen_with_timer_navigation("home", "next.yaml");
    const next = screen_with_timer_navigation("next", "home.yaml");
    const result = validate_package_references({
      manifest: manifest_listing(["home.yaml", "next.yaml"]),
      screens: new Map([["home.yaml", home], ["next.yaml", next]]),
      themes: new Map(),
      limits: DEFAULT_LIMITS,
    });
    expect(result.ok).toBe(true);
  });
});

describe('nested drawing dependency admission', () => {
 const nested_drawings:JsonValue[]=[
  {kind:'group',draw:[{kind:'repeat',count:0,items:[{kind:'image',x:0,y:0,width:10,height:10,asset:'shared/device-v1/responsive/icon.png'}]}]},
  {kind:'repeat',count:1,items:[{kind:'group',draw:[{kind:'image',x:0,y:0,width:10,height:10,asset:'shared/device-v1/responsive/icon.png'}]}]},
 ];
 for (const nested of nested_drawings) {
  it('requires declared shared images through nested drawing groups, even when not currently drawn', () => {
   const document:JsonValue={schema_version:'0.1',id:'home',root:{kind:'canvas',id:'drawing',draw:[nested]}};
   const home=required(decode_screen_value(document,DEFAULT_LIMITS,'home.yaml'));
   const check=(paths:readonly string[])=>validate_package_references({manifest:manifest_listing(paths),screens:new Map([['home.yaml',home]]),themes:new Map(),limits:DEFAULT_LIMITS});
   expect(check(['home.yaml'])).toMatchObject({ok:false,error:{code:'missing_file',path:'shared/device-v1/responsive/icon.png'}});
   expect(check(['home.yaml','shared/device-v1/responsive/icon.png']).ok).toBe(true);
  });
 }
});
