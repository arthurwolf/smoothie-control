import {expect, test} from "bun:test";
import {DISTRIBUTIONS, INPUT_KINDS, PLATFORMS, PLUGIN_RUNTIMES, QUALIFICATION_LEVELS, STORAGE_KINDS, SUPPORT_LEVELS, type HostCapabilities} from "../host_capabilities.ts";
import source from "../../../../contracts/capabilities/host-capabilities.json";

test("generated TypeScript lists equal the capability vocabulary", () => {
 expect<readonly string[]>(SUPPORT_LEVELS).toEqual(source.support_levels);
 expect<readonly string[]>(QUALIFICATION_LEVELS).toEqual(source.qualification_levels);
 expect<readonly string[]>(PLUGIN_RUNTIMES).toEqual(source.plugin_runtimes);
 expect<readonly string[]>(STORAGE_KINDS).toEqual(source.storage_kinds);
 expect<readonly string[]>(INPUT_KINDS).toEqual(source.input_kinds);
 expect<readonly string[]>(PLATFORMS).toEqual(source.platforms);
 expect<readonly string[]>(DISTRIBUTIONS).toEqual(source.distributions);
});

test("the capability interface has one field per support capability plus plugins, storage and inputs", () => {
 const sample: HostCapabilities = {serial_usb: "supported", serial_uart: "unsupported", http: "supported", websocket: "planned", audio: "optional", plugins: "wamr-interpreter", storage: "posix-folders", inputs: ["touch"]};
 expect(Object.keys(sample).sort()).toEqual([...source.support_capabilities, "plugins", "storage", "inputs"].sort());
});
