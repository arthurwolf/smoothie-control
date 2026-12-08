#!/usr/bin/env python3
"""Convert LVGL's generated Montserrat faces (plus the SC Symbols fallback glyphs) to LVGL binary fonts.

The firmware keeps only one compiled-in face; every other face is read from the SD card
(data/fonts/montserrat-<size>.bin) and loaded by the checked SD font decoder. The glyph
bitmaps, metrics and kerning are copied unchanged from lv_font_montserrat_<size>.c so the
rendering and text measurement stay identical to the former compiled-in fonts. The extra
glyphs the old symbol fallback provided (and the en/em dash) come from DejaVu Sans through
Pillow, exactly as generate_symbol_font.py rasterised them, and are appended after the
Montserrat glyph ids (DejaVu glyph shapes are under the Bitstream Vera/DejaVu licence, which permits embedding; Montserrat is OFL-1.1); kerning classes of the appended glyphs are 0 (no kerning).
"""
import argparse
import hashlib
import json
import re
import struct
from pathlib import Path
from PIL import ImageFont

SIZES = (12, 14, 16, 18, 20, 22, 24, 28, 32)
EXTRA_CODEPOINTS = (0xB2, 0xB7, 0xD7, 0x2013, 0x2014, 0x2026, 0x2039, 0x203A, 0x2212, 0x25B8, 0x25BE)
FORMAT0_TINY, SPARSE_FULL = 2, 1  # lv_font_fmt_txt_cmap_type_t values
SPARSE_TINY = 3


def numbers(text):
    return [int(token, 0) for token in re.findall(r"-?0x[0-9a-fA-F]+|-?\d+", text)]


def array(source, name):
    match = re.search(r"\b" + name + r"\[\]\s*=\s*\{(.*?)\};", source, re.S)
    if not match:
        raise SystemExit(f"array {name} not found")
    return numbers(re.sub(r"/\*.*?\*/", "", match.group(1), flags=re.S))


def field(source, name):
    match = re.search(r"\." + name + r"\s*=\s*(-?\d+)", source)
    if not match:
        raise SystemExit(f"field {name} not found")
    return int(match.group(1))


def parse_montserrat(path):
    source = path.read_text()
    bitmap = bytes(array(source, "glyph_bitmap"))
    glyph_block = re.search(r"glyph_dsc\[\]\s*=\s*\{(.*?)\n\};", source, re.S).group(1)
    glyphs = []
    for item in re.finditer(r"\{\.bitmap_index = (\d+), \.adv_w = (\d+), \.box_w = (\d+), \.box_h = (\d+), "
                            r"\.ofs_x = (-?\d+), \.ofs_y = (-?\d+)\}", glyph_block):
        glyphs.append(tuple(int(value) for value in item.groups()))
    unicode_list = array(source, "unicode_list_1")
    cmap_block = re.search(r"cmaps\[\]\s*=\s*\{(.*?)\n\};", source, re.S).group(1)
    ranges = re.findall(r"\.range_start = (\d+), \.range_length = (\d+), \.glyph_id_start = (\d+)", cmap_block)
    assert len(ranges) == 2 and "FORMAT0_TINY" in cmap_block and "SPARSE_TINY" in cmap_block, path
    (ascii_start, ascii_length, ascii_first), (sparse_start, sparse_length, sparse_first) = [tuple(map(int, r)) for r in ranges]
    assert (ascii_start, ascii_length, ascii_first) == (32, 95, 1)
    assert field(source, "bpp") == 4 and field(source, "bitmap_format") == 0 and field(source, "kern_classes") == 1
    return {
        "bitmap": bitmap, "glyphs": glyphs, "unicode_list": unicode_list,
        "sparse_start": sparse_start, "sparse_length": sparse_length, "sparse_first": sparse_first,
        "kern_left": array(source, "kern_left_class_mapping"), "kern_right": array(source, "kern_right_class_mapping"),
        "kern_values": [value if value < 128 else value - 256 for value in array(source, "kern_class_values")],
        "left_count": field(source, "left_class_cnt"), "right_count": field(source, "right_class_cnt"),
        "kern_scale": field(source, "kern_scale"), "line_height": field(source, "line_height"),
        "base_line": field(source, "base_line"), "underline_position": field(source, "underline_position"),
        "underline_thickness": field(source, "underline_thickness"),
    }


def extra_glyph(face, codepoint):
    mask, offset = face.getmask2(chr(codepoint), mode="L", anchor="ls")
    width, height = mask.size
    coverage = [(int(value) * 15 + 127) // 255 for value in mask]
    packed = bytearray()
    for index in range(0, len(coverage), 2):
        packed.append((coverage[index] << 4) | (coverage[index + 1] if index + 1 < len(coverage) else 0))
    return bytes(packed), round(face.getlength(chr(codepoint)) * 16), width, height, offset[0], -(offset[1] + height)


def table(label, payload):
    return struct.pack("<I4s", 8 + len(payload), label) + payload


def build(font, size, symbol_font):
    glyphs = font["glyphs"]
    bitmap = font["bitmap"]
    records = []  # (adv_w, box_w, box_h, ofs_x, ofs_y, bitmap bytes)
    for index, (start, adv, width, height, ofs_x, ofs_y) in enumerate(glyphs):
        length = (width * height * 4 + 7) // 8
        records.append((adv, width, height, ofs_x, ofs_y, bitmap[start:start + length]))
        following = glyphs[index + 1][0] if index + 1 < len(glyphs) else len(bitmap)
        assert width * height == 0 or following - start == length, (size, index)
    sparse = {font["sparse_start"] + offset: font["sparse_first"] + position
              for position, offset in enumerate(font["unicode_list"])}
    face = ImageFont.truetype(str(symbol_font), size)
    for codepoint in EXTRA_CODEPOINTS:
        assert codepoint not in sparse
        packed, adv, width, height, ofs_x, ofs_y = extra_glyph(face, codepoint)
        sparse[codepoint] = len(records)
        records.append((adv, width, height, ofs_x, ofs_y, packed))
    ordered = sorted(sparse)
    first = font["sparse_first"]
    unicode_list = [codepoint - font["sparse_start"] for codepoint in ordered]
    id_offsets = [sparse[codepoint] - first for codepoint in ordered]
    assert all(0 <= value < 65536 for value in unicode_list + id_offsets)

    glyph_payload = bytearray()
    offsets = []
    for adv, width, height, ofs_x, ofs_y, data in records:
        offsets.append(8 + len(glyph_payload))
        # Header bits (MSB first): 16 advance, 8+8 signed offsets, 8+8 box size = 48 bits, byte aligned.
        glyph_payload += struct.pack(">HbbBB", adv, ofs_x, ofs_y, width, height) + data
    glyf = table(b"glyf", bytes(glyph_payload))

    loca = table(b"loca", struct.pack("<I", len(records)) + b"".join(struct.pack("<I", value) for value in offsets))

    cmap_header = 8 + 4 + 2 * 16
    sparse_bytes = b"".join(struct.pack("<H", value) for value in unicode_list) + b"".join(struct.pack("<H", value) for value in id_offsets)
    cmap_payload = struct.pack("<I", 2)
    cmap_payload += struct.pack("<IIHHHBB", cmap_header, 32, 95, 1, 0, FORMAT0_TINY, 0)
    cmap_payload += struct.pack("<IIHHHBB", cmap_header, font["sparse_start"], font["sparse_length"], first,
                                len(unicode_list), SPARSE_FULL, 0)
    cmap_payload += sparse_bytes
    cmap = table(b"cmap", cmap_payload)

    total = len(records)
    pad = [0] * (total - len(font["kern_left"]))
    left = bytes(font["kern_left"] + pad)
    right = bytes(font["kern_right"] + [0] * (total - len(font["kern_right"])))
    values = struct.pack(f"<{len(font['kern_values'])}b", *font["kern_values"])
    assert len(font["kern_values"]) == font["left_count"] * font["right_count"]
    kern = table(b"kern", struct.pack("<B3xHBB", 3, total, font["left_count"], font["right_count"]) + left + right + values)

    ascent = font["line_height"] - font["base_line"]
    head_payload = struct.pack("<IHHHhHhHhhHH9BBhH", 1, 4, size, ascent, -font["base_line"], ascent, -font["base_line"], 0,
                               0, 0, 0, font["kern_scale"], 1, 1, 1, 4, 8, 8, 16, 0, 0, 0,
                               font["underline_position"], font["underline_thickness"])
    head = table(b"head", head_payload)
    assert len(head) == 48, len(head)
    return head + cmap + loca + glyf + kern


def verify(data, size, font):
    """Re-read the file the way lv_binfont_loader.c does and compare with the source font."""
    def label(position, name):
        length, found = struct.unpack_from("<I4s", data, position)
        assert found == name, (found, name)
        return length
    head_length = label(0, b"head")
    cmap_start = head_length
    cmap_length = label(cmap_start, b"cmap")
    loca_start = cmap_start + cmap_length
    loca_length = label(loca_start, b"loca")
    glyph_start = loca_start + loca_length
    glyph_length = label(glyph_start, b"glyf")
    kern_start = glyph_start + glyph_length
    kern_length = label(kern_start, b"kern")
    assert kern_start + kern_length == len(data)
    count = struct.unpack_from("<I", data, loca_start + 8)[0]
    offsets = struct.unpack_from(f"<{count}I", data, loca_start + 12) + (glyph_length,)
    for index, (start, adv, width, height, ofs_x, ofs_y) in enumerate(font["glyphs"]):
        position = glyph_start + offsets[index]
        got = struct.unpack_from(">HbbBB", data, position)
        assert got == (adv, ofs_x, ofs_y, width, height), (size, index, got)
        length = (width * height * 4 + 7) // 8 if index else 0
        assert offsets[index + 1] - offsets[index] - 6 == length
        assert data[position + 6:position + 6 + length] == font["bitmap"][start:start + length]
    entries = struct.unpack_from("<I", data, cmap_start + 8)[0]
    assert entries == 2
    _, ascii_start, ascii_length, ascii_first, _, kind0, _ = struct.unpack_from("<IIHHHBB", data, cmap_start + 12)
    offset, sparse_start, _, first, listed, kind1, _ = struct.unpack_from("<IIHHHBB", data, cmap_start + 28)
    assert (kind0, kind1) == (FORMAT0_TINY, SPARSE_FULL) and ascii_first == 1
    unicode_list = struct.unpack_from(f"<{listed}H", data, cmap_start + offset)
    ids = struct.unpack_from(f"<{listed}H", data, cmap_start + offset + 2 * listed)
    assert list(unicode_list) == sorted(unicode_list)
    mapped = {sparse_start + u: first + i for u, i in zip(unicode_list, ids)}
    for position, offset_in_font in enumerate(font["unicode_list"]):
        assert mapped[font["sparse_start"] + offset_in_font] == font["sparse_first"] + position
    for codepoint in EXTRA_CODEPOINTS:
        assert mapped[codepoint] >= len(font["glyphs"]) and mapped[codepoint] < count
    kind, mapping, rows, cols = struct.unpack_from("<B3xHBB", data, kern_start + 8)
    assert kind == 3 and mapping == count and (rows, cols) == (font["left_count"], font["right_count"])
    left = data[kern_start + 16:kern_start + 16 + mapping]
    assert list(left[:len(font["kern_left"])]) == font["kern_left"] and not any(left[len(font["kern_left"]):])


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--lvgl-fonts", type=Path, required=True, help="folder holding lv_font_montserrat_<size>.c")
    parser.add_argument("--symbol-font", type=Path, required=True, help="DejaVuSans.ttf")
    parser.add_argument("--out", type=Path, required=True, help="output folder (data/fonts)")
    args = parser.parse_args()
    args.out.mkdir(parents=True, exist_ok=True)
    for size in SIZES:
        font = parse_montserrat(args.lvgl_fonts / f"lv_font_montserrat_{size}.c")
        data = build(font, size, args.symbol_font)
        verify(data, size, font)
        target = args.out / f"montserrat-{size}.bin"
        target.write_bytes(data)
        print(json.dumps({"type": "artifact", "path": str(target), "bytes": len(data),
                          "sha256": hashlib.sha256(data).hexdigest(), "glyphs": len(font["glyphs"])}))


if __name__ == "__main__":
    main()
