/**
 * Media type of an interface file from its extension. package.yaml no longer lists files with their media types
 * (plan U9), so readers that need a type (image decode, graph inspection) derive it here, in one place.
 */
export const RASTER_TYPES = { png: 'image/png', jpg: 'image/jpeg', jpeg: 'image/jpeg', gif: 'image/gif' } as const;
const bounded = new Set<string>(Object.values(RASTER_TYPES));
/** Only formats with a pre-decode size check may reach the bitmap decoder. */
export function supports_raster(type: string): boolean { return bounded.has(type); }
const MEDIA_TYPES: Readonly<Record<string, string>> = {
 yaml: 'application/yaml', yml: 'application/yaml', ...RASTER_TYPES,
 webp: 'image/webp', avif: 'image/avif', svg: 'image/svg+xml', wav: 'audio/wav', mp3: 'audio/mpeg', ogg: 'audio/ogg',
 wasm: 'application/wasm', txt: 'text/plain', bin: 'application/octet-stream',
};

/** `application/octet-stream` when the extension is unknown or absent. */
export function media_type_for(path: string): string {
 const name = path.slice(path.lastIndexOf('/') + 1);
 const dot = name.lastIndexOf('.');
 if (dot <= 0) return 'application/octet-stream';
 return MEDIA_TYPES[name.slice(dot + 1).toLowerCase()] ?? 'application/octet-stream';
}

/** True for `.yaml` / `.yml` sources (screens, themes, metadata). */
export function is_yaml_path(path: string): boolean {
 return /\.ya?ml$/iu.test(path);
}
