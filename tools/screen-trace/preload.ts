// Bun cannot evaluate Vite's import.meta.glob used by the reviewer's machine configs; read the same files directly.
import { plugin } from "bun";
import { readFileSync, readdirSync } from "node:fs";

plugin({
    name: "review-configs-glob",
    setup(build) {
        build.onLoad({ filter: /ui\/src\/review_configs\.ts$/ }, args => {
            const dir = new URL("../../ui/fixtures/machines/", import.meta.url).pathname;
            const files: Record<string, string> = {};
            for (const id of readdirSync(dir)) {
                try { files[`../fixtures/machines/${id}/config.ini`] = readFileSync(`${dir}${id}/config.ini`, "utf8"); } catch { /* no config */ }
            }
            const source = readFileSync(args.path, "utf8").replace(/import\.meta\.glob<string>\([^;]*\);/, `${JSON.stringify(files)};`);
            return { contents: source, loader: "ts" };
        });
    },
});
