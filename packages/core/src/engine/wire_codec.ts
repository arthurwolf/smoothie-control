/**
 * JSON text of the engine boundary. `Uint8Array` values travel as {"$bytes": base64} in both directions;
 * every other value is plain JSON with the shapes of @smoothie-control/contracts.
 */
const BASE64_ALPHABET = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
const BASE64_DIGITS = new Map<string, number>([...BASE64_ALPHABET].map((character, index) => [character, index]));

/** Standard padded base64 of a byte array (portable across browsers, Bun and Electron). */
export function bytes_to_base64(bytes: Uint8Array): string {
    // Modern runtimes can encode the exact view in native code without building
    // many temporary strings. Keep the portable path for older browsers.
    const native = (bytes as Uint8Array & { toBase64?: () => string }).toBase64;
    if (typeof native === "function") return native.call(bytes);
    let text = "";
    for (let index = 0; index < bytes.length; index += 3) {
        const a = bytes[index] ?? 0, b = bytes[index + 1] ?? 0, c = bytes[index + 2] ?? 0;
        const triple = (a << 16) | (b << 8) | c;
        text += BASE64_ALPHABET[(triple >> 18) & 63]! + BASE64_ALPHABET[(triple >> 12) & 63]!;
        text += index + 1 < bytes.length ? BASE64_ALPHABET[(triple >> 6) & 63]! : "=";
        text += index + 2 < bytes.length ? BASE64_ALPHABET[triple & 63]! : "=";
    }
    return text;
}

/** Inverse of bytes_to_base64; characters outside the alphabet (padding) are skipped. */
export function base64_to_bytes(text: string): Uint8Array {
    const out = new Uint8Array(Math.floor(text.replace(/=+$/u, "").length * 3 / 4));
    let buffer = 0, bits = 0, length = 0;
    for (const character of text) {
        const digit = BASE64_DIGITS.get(character);
        if (digit === undefined) continue;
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
    return JSON.stringify(value, (_key, item: unknown) => item instanceof Uint8Array ? { $bytes: bytes_to_base64(item) } : item);
}

/** Parse a reply; {"$bytes": ...} objects become Uint8Array again. */
export function decode_wire(text: string): unknown {
    // JSON keys can escape any character as a Unicode sequence.
    if (!text.includes('"$bytes"') && !text.includes("\\u")) return JSON.parse(text);
    return JSON.parse(text, (_key, item: unknown) => {
        if (item === null || typeof item !== "object" || Array.isArray(item)) return item;
        const record = item as Record<string, unknown>;
        const keys = Object.keys(record);
        return keys.length === 1 && keys[0] === "$bytes" && typeof record.$bytes === "string" ? base64_to_bytes(record.$bytes) : item;
    });
}
