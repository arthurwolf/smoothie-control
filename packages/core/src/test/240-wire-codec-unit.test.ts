import { describe, expect, it } from "bun:test";
import { bytes_to_base64, decode_wire, encode_wire } from "../engine/wire_codec.ts";

describe("engine replies", () => {
    it("should decode every padding length and retain tolerant byte tags", () => {
        for (const length of [0, 1, 2, 3, 255, 256, 257, 4096]) {
            const bytes = Uint8Array.from({ length }, (_, index) => index & 255);
            expect(decode_wire(encode_wire(bytes))).toEqual(bytes);
        }
        for (const text of ["QQ", "Q!Q=", "Q Q==", "QQ==="]) {
            expect(decode_wire(JSON.stringify({ $bytes: text }))).toEqual(new Uint8Array([65]));
        }
    });
    it("should preserve plain replies, byte tags and escaped keys", () => {
        const plain = { text: "$bytes", values: [{ ok: true }, null] };
        expect(decode_wire(encode_wire(plain))).toEqual(plain);
        const bytes = new Uint8Array([0, 1, 255]);
        expect(decode_wire(encode_wire([bytes]))).toEqual([bytes]);
        expect(decode_wire('{"\\u0024bytes":"AAH/"}')).toEqual(bytes);
        expect(decode_wire('{"$bytes":"QQ==","x":2}')).toEqual({ $bytes: "QQ==", x: 2 });
    });

    it("should encode exact byte views with native and portable paths", () => {
        const source = new Uint8Array([99, 0, 1, 254, 255, 88]);
        for (let length = 0; length <= 4; length++) {
            const view = source.subarray(1, 1 + length);
            const expected = Buffer.from(view).toString("base64");
            expect(bytes_to_base64(view)).toBe(expected);
            Object.defineProperty(view, "toBase64", { value: undefined });
            expect(bytes_to_base64(view)).toBe(expected);
        }
        const view = source.subarray(1, 4);
        let receiver: Uint8Array | undefined;
        Object.defineProperty(view, "toBase64", { value: function(this: Uint8Array) { receiver = this; return "AAH+"; } });
        expect(bytes_to_base64(view)).toBe("AAH+");
        expect(receiver).toBe(view);
        const all_bytes = Uint8Array.from({ length: 1027 }, (_, index) => index & 255);
        for (const length of [255, 256, 257, 1024, 1025]) {
            const slice = all_bytes.subarray(1, 1 + length);
            const expected = Buffer.from(slice).toString("base64");
            expect(bytes_to_base64(slice)).toBe(expected);
            Object.defineProperty(slice, "toBase64", { value: undefined });
            expect(bytes_to_base64(slice)).toBe(expected);
        }
    });
});

it('handles Bun file buffers without converting ordinary application records', () => {
    const bytes = Buffer.from([9, 1, 2, 255, 8]).subarray(1, 4);
    const plain = { type: 'Buffer', data: [1, 2, 255] };
    expect(decode_wire(encode_wire({ bytes, plain }))).toEqual({ bytes: Uint8Array.of(1, 2, 255), plain });
    expect(decode_wire(encode_wire(bytes))).toEqual(Uint8Array.of(1, 2, 255));
});

it('keeps the portable path exact for large views and irregular padding', () => {
    const view = Uint8Array.from({ length: 65537 }, (_, i) => i & 255);
    Object.defineProperty(view, 'toBase64', { value: undefined });
    const text = bytes_to_base64(view);
    expect(text).toBe(Buffer.from(view).toString('base64'));
    const irregular = text.slice(0, 7) + '='.repeat(4096) + 'Ω' + text.slice(7);
    expect(decode_wire(JSON.stringify({ $bytes: irregular }))).toEqual(view);
});
