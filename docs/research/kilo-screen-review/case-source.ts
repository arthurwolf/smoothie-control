import { dirname, isAbsolute, relative, resolve, sep } from "node:path";
import type { MatrixCase } from "./run-cases";

function record(value: unknown): Record<string, unknown> | undefined {
    if (typeof value !== "object" || value === null || Array.isArray(value)) return undefined;
    return value as Record<string, unknown>;
}

function inside(parent: string, child: string): boolean {
    const path = relative(parent, child);
    return !isAbsolute(path) && path !== ".." && !path.startsWith(".." + sep);
}

export interface ReviewCaseSource {
    readonly package_directory: string;
    readonly resolved_route: string;
    readonly source: string;
    readonly alias_source?: string;
    readonly parameters: Readonly<Record<string, string>>;
    readonly component_kinds: readonly string[];
}

/** Read the exact authored YAML immediately before rendering the case. */
export async function read_case_source(project: string, item: MatrixCase): Promise<ReviewCaseSource> {
    const requested_path = resolve(project, item.source);
    if (!inside(project, requested_path) || isAbsolute(item.route)) {
        throw Error(`Invalid review source path: ${item.source}`);
    }
    const package_directory = item.route.split("/").slice(1).reduce(path => dirname(path), dirname(requested_path));
    if (resolve(package_directory, item.route) !== requested_path) {
        throw Error(`Review route does not match its source: ${item.route}`);
    }
    // Pointer screens name shared screens as "shared/...", which live outside the interface folder.
    const shared_directory = resolve(project, "examples/shared-screens");
    const is_shared = (path: string) => !inside(package_directory, path) && inside(shared_directory, path);
    let path = requested_path;
    let parameters = item.parameters;
    let alias_source: string | undefined;
    const visited = new Set<string>();
    for (;;) {
        if (!(inside(package_directory, path) || is_shared(path)) || visited.has(path)) {
            throw Error(`Invalid alias destination in review route: ${item.route}`);
        }
        visited.add(path);
        const source = await Bun.file(path).text();
        const document = record(Bun.YAML.parse(source));
        if (!document?.root) throw Error(`Review source has no screen root: ${path}`);
        const alias = record(record(document.extensions)?.["smoothie-control:route-alias"]);
        if (!alias) {
            const found = new Set<string>();
            collect_node_kinds(document.root, found);
            if (Array.isArray(document.variants)) {
                for (const variant of document.variants) collect_node_kinds(record(variant)?.root, found);
            }
            return {
                package_directory, resolved_route: is_shared(path) ? "shared/" + relative(shared_directory, path) : relative(package_directory, path), source,
                alias_source, parameters, component_kinds: [...found].sort(),
            };
        }
        const bindings = record(alias.arguments);
        if (alias.kind !== "navigate" || typeof alias.target !== "string" || !bindings || Object.values(bindings).some(value => typeof value !== "string")) {
            throw Error(`Invalid literal arguments in screen alias: ${path}`);
        }
        alias_source ??= source;
        parameters = bindings as Record<string, string>;
        path = alias.target.startsWith("shared/")
            ? resolve(shared_directory, alias.target.slice("shared/".length))
            : resolve(package_directory, alias.target);
    }
}

function collect_node_kinds(value: unknown, found: Set<string>): void {
    if (Array.isArray(value)) {
        for (const item of value) collect_node_kinds(item, found);
        return;
    }
    const object = record(value);
    if (!object) return;
    if (typeof object.id === "string" && typeof object.kind === "string") found.add(object.kind);
    for (const child of Object.values(object)) collect_node_kinds(child, found);
}
