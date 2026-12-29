import policy from '../../examples/shared-screens/source/library.json';

/** Resolve built-in packages only. User installations may supply additional libraries. */
export function bundled_member(path: string, required: ReadonlySet<string>): boolean {
    const local = path.slice('shared/'.length);
    return policy.common.some(prefix => local.startsWith(prefix)) ||
        local.startsWith(policy.icons) || required.has(path);
}

/** Keep all references in all variants, including prefixes completed by the short rail. */
export function referenced_icons(documents: Iterable<string>): Set<string> {
    const names = new Set(policy.runtime_icons.map(name => 'shared/' + policy.icons + name + '.png'));
    for (const document of documents) {
        for (const match of document.matchAll(/shared\/icons\/[\w-]+\.png/g)) names.add(match[0]);
    }
    return names;
}
