import { AsyncLocalStorage } from "node:async_hooks";
import { parseArgs } from "node:util";
import { cp, mkdir, mkdtemp, rm, writeFile } from "node:fs/promises";
import { join, resolve } from "node:path";
import { open_capture } from "./capture-case";
import { create_review_gateway, type ReviewModel, type ReviewOutcome } from "./gateway-review";
import { DEFAULT_PARALLEL, run_cases, type MatrixCase } from "./run-cases";

const { values } = parseArgs({
    args: Bun.argv.slice(2), strict: true,
    options: {
        full: { type: "boolean" }, limit: { type: "string" }, live: { type: "boolean" },
        interface: { type: "string" }, route: { type: "string" }, preset: { type: "string" },
        output: { type: "string" }, bundle: { type: "string" }, chromium: { type: "string" },
        parallel: { type: "string" }, help: { type: "boolean", short: "h" },
    },
});
const { full, limit, live, output, bundle } = values;
if (values.help) {
    console.log([
        "Smoothie Control screen review",
        "  --full --live                          Review the complete matrix through Kilo Gateway.",
        "  --limit COUNT                          Capture a bounded sample with simulated reviews.",
        "  --output DIRECTORY                     Override the project default data/kilo-review.",
        "  --interface ID --route PATH --preset ID  Filter a bounded run. Add --live to call the models.",
        "  --bundle PATH                         Use a prebuilt renderer for a bounded check.",
        `  --parallel COUNT                       Max concurrent model calls (default ${DEFAULT_PARALLEL}).`,
        "  --chromium PATH                       Use a custom Chromium launcher.",
    ].join("\n"));
    process.exit(0);
}
if (Boolean(full) === Boolean(limit) || output === "" ||
    (limit !== undefined && (!/^\d+$/.test(limit) || Number(limit) < 1 || !Number.isSafeInteger(Number(limit))))) {
    throw Error("Supply either --full --live or --limit COUNT. If supplied, --output must be a non-empty directory path.");
}
if (full && (!live || values.interface || values.route || values.preset || bundle)) {
    throw Error("--full requires --live, a fresh renderer build, and the complete interface, route and display matrix.");
}

const parallel = values.parallel === undefined ? DEFAULT_PARALLEL : Number(values.parallel);
if ((values.parallel !== undefined && !/^\d+$/.test(values.parallel)) || !Number.isSafeInteger(parallel) || parallel < 1) {
    throw Error("--parallel requires a positive integer.");
}

const project = resolve(import.meta.dir, "../../..");
const inventory_arguments = [];
for (const key of ["limit", "interface", "route", "preset"] as const) {
    const value = values[key];
    if (value !== undefined) inventory_arguments.push("--" + key, value);
}
const inventory = Bun.spawn(["python3", resolve(import.meta.dir, "inventory.py"), ...inventory_arguments], {
    stdout: "pipe", stderr: "inherit",
});
const inventory_text = await new Response(inventory.stdout).text();
if (await inventory.exited !== 0) throw Error("The screen review inventory could not be read.");
const cases = inventory_text.trim().split("\n").filter(Boolean).map(line => JSON.parse(line) as MatrixCase);
if (!cases.length) throw Error("No screen review case matches the selected filters.");

// Dry captures use a different output root to keep simulated outcomes out of paid-review resumptions.
const results_root = output === undefined ? join(project, "data", "kilo-review") : resolve(output);
const output_root = live ? results_root : join(results_root, "capture-check");
async function build_bundle(): Promise<{ artifact: string; directory: string }> {
    const scratch = "/media/arthur/tmp";
    if (Bun.spawnSync(["mountpoint", "-q", scratch]).exitCode !== 0) {
        throw Error(`The renderer build scratch disk is not mounted at ${scratch}.`);
    }
    const out = await mkdtemp(join(scratch, "smoothie-control-review-renderer-"));
    await writeFile(join(out, ".scratch-reaper"), "");
    const include = [
        "contracts", "native/core", "native/wasm", "packages", "themes", "package.json", "bun.lock",
        "tsconfig.json", "web/tsconfig.json", "web/package.json",
        "web/scripts/screen-review-capture.ts", "web/scripts/build-screen-review-capture.sh",
    ];
    const script = "web/scripts/build-screen-review-capture.sh";
    const remote = Bun.spawnSync(["ssh", "-o", "BatchMode=yes", "-o", "ConnectTimeout=10", "ni-vm", "true"]).exitCode === 0;
    let build;
    let bundle_root = out;
    if (remote) {
        build = Bun.spawn([
            "ni-build", "arm", "--root", project, ...include.flatMap(path => ["--include", path]), "--out", out,
            "--", "bash", script,
        ], { stdout: "inherit", stderr: "inherit" });
    } else {
        console.log("Build machine ni-vm is unreachable: building the screen renderer on this machine.");
        bundle_root = join(out, "source");
        for (const path of include) {
            await cp(join(project, path), join(bundle_root, path), {
                recursive: true, filter: from => !from.endsWith("/node_modules"),
            });
        }
        const priority = Bun.which("background-run");
        build = Bun.spawn([...(priority ? [priority] : []), "bash", script], {
            cwd: bundle_root, stdout: "inherit", stderr: "inherit",
            env: {
                ...process.env, NI_BUILD_REMOTE_JOB: "local", TMPDIR: out,
                SMOOTHIE_EMSDK: process.env.SMOOTHIE_EMSDK ?? "/media/arthur/build/smoothie-control-review-emsdk",
            },
        });
    }
    if (await build.exited !== 0) throw Error(`Screen review renderer build failed. Build output directory: ${out}`);
    if (!remote) await rm(join(out, "screen-review-web-work"), { recursive: true, force: true });
    const artifact = join(bundle_root, "screen-review-bundle", "capture.js");
    if (!await Bun.file(artifact).exists()) throw Error(`Missing screen review build artifact: ${artifact}`);
    return { artifact, directory: out };
}
// One shared screen is reviewed once; record which other sets show it so findings can be traced back.
await mkdir(output_root, { recursive: true });
await writeFile(join(output_root, "shared-screen-users.jsonl"), cases.filter(item => item.also_used_by?.length)
    .map(item => JSON.stringify({ interface: item.interface, route: item.route, preset: item.viewport.preset, also_used_by: item.also_used_by }) + "\n").join(""));
const built = bundle ? undefined : await build_bundle();
let capture: Awaited<ReturnType<typeof open_capture>> | undefined;
try {
    const artifact = built?.artifact ?? resolve(bundle!);
    const model_activity = new AsyncLocalStorage<(message: string, backoff_ms?: number) => void>();
    const gateway = live ? await create_review_gateway(event => {
        if (event.model && event.outcome === "retry") {
            model_activity.getStore()?.(`Retry ${event.attempt + 1}/${event.max_attempts}`, event.retry_delay_ms ?? 0);
        }
    }) : undefined;
    capture = await open_capture(project, artifact, values.chromium ?? "/snap/bin/chromium");
    const success = await run_cases({
        cases, total: cases.length, output: output_root, capture: item => capture!.capture(item), capture_available: () => capture!.available(),
        async restart_capture() {
            await capture!.close().catch(() => {});
            capture = await open_capture(project, artifact, values.chromium ?? "/snap/bin/chromium");
        }, simulated: !live, parallel,
        async review(model: ReviewModel, item, activity): Promise<ReviewOutcome> {
            if (gateway) {
                return await model_activity.run(activity, () => gateway(model, {
                    case_id: item.context.case_id, prompt: item.prompt, context: item.request_context, image: item.png,
                }, activity));
            }
            return Promise.resolve({
                status: "ok", raw: "", usage: null, finish_reason: null, returned_model: null,
                findings: { case_id: item.context.case_id, problems: [], improvements: [] },
            });
        },
    });
    if (!success) process.exitCode = 1;
} finally {
    try {
        await capture?.close();
    } finally {
        if (built) await rm(built.directory, { recursive: true, force: true });
    }
}
