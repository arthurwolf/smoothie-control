import { expect, test } from "bun:test";
import { resolve } from "node:path";
import { read_case_source } from "./case-source";

const project = resolve(import.meta.dir, "../../..");

test("a pointer screen with no arguments resolves into the shared screen folder", async () => {
    const source = await read_case_source(project, {
        interface: "universal", route: "absolute-move.yaml", title: "Absolute move", parameters: {},
        source: "examples/interface-sets/universal/absolute-move.yaml",
        viewport: { preset: "panel-landscape", width: 800, height: 480, shape: "rect" },
    });
    expect(source.resolved_route).toBe("shared/machine-v1/common/absolute-move.yaml");
    expect(source.package_directory).toBe(resolve(project, "examples/interface-sets/universal"));
    expect(source.alias_source).toContain("route-alias");
    expect(source.source).not.toContain("route-alias");
});
