/**
 * JSON text of the engine boundary. `Uint8Array` values travel as {"$bytes": base64} in both directions;
 * every other value is plain JSON with the shapes of @smoothie-control/contracts.
 */
const BASE64_ALPHABET = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
const BASE64_CODES = new TextEncoder().encode(BASE64_ALPHABET);
const BASE64_DIGITS = new Int16Array(128).fill(-1);
for (const [digit, code] of BASE64_CODES.entries()) BASE64_DIGITS[code] = digit;
const ASCII = new TextDecoder();

/** Standard padded base64 of a byte array (portable across browsers, Bun and Electron). */
export function bytes_to_base64(bytes: Uint8Array): string {
    // Modern runtimes can encode the exact view in native code without building
    // many temporary strings. Keep the portable path for older browsers.
    const native = (bytes as Uint8Array & { toBase64?: () => string }).toBase64;
    if (typeof native === "function") return native.call(bytes);
    const out = new Uint8Array(Math.ceil(bytes.length / 3) * 4);
    let at = 0;
    for (let index = 0; index < bytes.length; index += 3) {
        const triple = (bytes[index]! << 16) | ((bytes[index + 1] ?? 0) << 8) | (bytes[index + 2] ?? 0);
        out[at++] = BASE64_CODES[(triple >> 18) & 63]!;
        out[at++] = BASE64_CODES[(triple >> 12) & 63]!;
        out[at++] = index + 1 < bytes.length ? BASE64_CODES[(triple >> 6) & 63]! : 61;
        out[at++] = index + 2 < bytes.length ? BASE64_CODES[triple & 63]! : 61;
    }
    return ASCII.decode(out);
}

/** Inverse of bytes_to_base64; characters outside the alphabet (padding) are skipped. */
export function base64_to_bytes(text: string): Uint8Array {
    // Engine replies use padded standard base64. Preserve the tolerant reader
    // for other inputs and for hosts without the typed-array decoder.
    const native = (Uint8Array as typeof Uint8Array & { fromBase64?: (value: string) => Uint8Array }).fromBase64;
    if (typeof native === "function" && text.length % 4 === 0 && /^[A-Za-z0-9+/]*={0,2}$/u.test(text)) {
        return native.call(Uint8Array, text);
    }
    let end = text.length;
    while (end && text.charCodeAt(end - 1) === 61) --end;
    const out = new Uint8Array(Math.floor(end * 3 / 4));
    let buffer = 0, bits = 0, length = 0;
    for (let i = 0; i < end; ++i) {
        const digit = BASE64_DIGITS[text.charCodeAt(i)] ?? -1;
        if (digit < 0) continue;
        buffer = ((buffer << 6) | digit) & 0xFFFFFF;
        bits += 6;
        if (bits >= 8) {
            bits -= 8;
            out[length++] = (buffer >> bits) & 0xFF;
        }
    }
    return out.subarray(0, length);
}

/** Serialize a request; byte arrays become {"$bytes": ...}. */
export function encode_wire(value: unknown): string {
    return JSON.stringify(value, function (this: object, key, item: unknown) {
        if (item instanceof Uint8Array) return { $bytes: bytes_to_base64(item) };
        // Bun file buffers run toJSON before the replacer. Only restore real
        // typed arrays, leaving plain records with the same shape alone.
        if (item && typeof item === "object" && "type" in item && item.type === "Buffer") {
            const original: unknown = Object.getOwnPropertyDescriptor(this, key)?.value;
            if (original instanceof Uint8Array) return { $bytes: bytes_to_base64(original) };
        }
        return item;
    });
}

/** Parse a reply; {"$bytes": ...} objects become Uint8Array again. */
export function decode_wire(text: string): unknown {
    // JSON keys can escape any character as a Unicode sequence.
    if (!text.includes('"$bytes"') && !text.includes("\\u")) return JSON.parse(text);
    return JSON.parse(text, (_key, item: unknown) => {
        if (item === null || typeof item !== "object" || Array.isArray(item)) return item;
        const record = item as Record<string, unknown>;
        if (typeof record.$bytes !== "string" || !Object.hasOwn(record, "$bytes")) return item;
        return Object.keys(record).length === 1 ? base64_to_bytes(record.$bytes) : item;
    });
}
