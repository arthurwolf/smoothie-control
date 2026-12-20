import { describe, expect, it } from "bun:test";
import { bytes_to_base64, decode_wire, encode_wire } from "../engine/wire_codec.ts";

describe("engine replies", () => {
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
