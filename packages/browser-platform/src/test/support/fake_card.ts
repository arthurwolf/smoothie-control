// Ours
import type { DirectoryHandle, FileHandle } from '../../content/directory_source';

/** In-memory File System Access card: flat path map plus a log of every mutation, in order. */
export class FakeCard {
    readonly files = new Map<string, Uint8Array>();
    readonly directories = new Set<string>(['']);
    readonly log: string[] = [];
    readonly reads: string[] = [];
    add(path: string, bytes: Uint8Array): void {
        const parts = path.split('/');
        for (let depth = 1; depth < parts.length; ++depth) this.directories.add(parts.slice(0, depth).join('/'));
        this.files.set(path, bytes);
    }
    handle(prefix = ''): DirectoryHandle {
        const card = this;
        const at = (name: string): string => prefix ? `${prefix}/${name}` : name;
        const missing = (): never => { throw new DOMException('missing', 'NotFoundError'); };
        return {
            kind: 'directory', name: prefix.split('/').at(-1) ?? 'card',
            entries: async function* (this: void) {
                const children = (path: string): boolean => path !== '' && path.slice(0, Math.max(0, path.lastIndexOf('/'))) === prefix;
                for (const path of card.directories) if (children(path)) yield [path.split('/').at(-1)!, card.handle(path)] as [string, DirectoryHandle];
                for (const path of card.files.keys()) if (children(path)) yield [path.split('/').at(-1)!, card.file(path)] as [string, FileHandle];
            },
            getDirectoryHandle: async (name, options) => {
                if (!this.directories.has(at(name))) { if (!options?.create) missing(); this.directories.add(at(name)); }
                return this.handle(at(name));
            },
            getFileHandle: async (name, options) => {
                if (!this.files.has(at(name))) { if (!options?.create) missing(); this.files.set(at(name), new Uint8Array()); }
                return this.file(at(name));
            },
            removeEntry: async name => { if (!this.files.delete(at(name))) missing(); this.log.push(`remove ${at(name)}`); },
        };
    }
    file(path: string): FileHandle {
        return {
            kind: 'file',
            getFile: async () => {
                this.reads.push(path);
                return new File([Uint8Array.from(this.files.get(path)!)], path, { lastModified: 1_700_000_000_500 });
            },
            createWritable: async () => {
                let staged = new Uint8Array();
                return {
                    write: async (bytes: Uint8Array) => { staged = Uint8Array.from(bytes); },
                    close: async () => { this.files.set(path, staged); this.log.push(`write ${path}`); },
                    abort: async () => undefined,
                };
            },
        };
    }
}
