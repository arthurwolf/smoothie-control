"""Annotate HTML from stdin containing div.pair with two captioned figure buttons.

Pass the directory containing the page as the sole argument. Emit offline HTML
to stdout. Precompute from local originals so file:// needs no canvas access.
"""
from pathlib import Path
import html
import re
import sys

import numpy as np
from PIL import Image
from scipy import ndimage

CSS = """
<style id="pixel-comparison">
.pair .diff-trigger{position:relative;display:block;padding:0;border:0;background:transparent;cursor:zoom-in}
.diff-trigger img{display:block}
.diff-trigger svg{position:absolute;inset:0;width:100%;height:100%;pointer-events:none;opacity:0}
.diff-trigger:hover svg,.diff-trigger:focus-visible svg,figure:has(.diff-pin:checked) .diff-trigger svg{opacity:1}
.diff-trigger rect{fill:none;stroke:#ffcf42;stroke-width:2;vector-effect:non-scaling-stroke;filter:drop-shadow(0 0 1px #000)}
.pair .pixel-rate{font:600 14px/1.5 system-ui;letter-spacing:normal;color:#ffda78}
.pair .pixel-rate.same{color:#c3d1d1}
.pair .pin{display:inline-flex;align-items:center;gap:4px;cursor:pointer;letter-spacing:0;font:14px/1.5 system-ui}
.diff-pin{accent-color:#ffcf42}
</style>
"""


def compare(before, after):
    """Count exactly, then group nearby marks only for the outlines."""
    if before.shape != after.shape:
        raise ValueError(f"Different image sizes {before.shape} and {after.shape}")
    mask = np.any(before != after, axis=2)
    height, width = mask.shape
    changed = int(mask.sum())
    if not changed:
        return '<span class="pixel-rate same">0.00% · identical</span>', ''
    percentage = changed * 100 / mask.size
    rate = f'{percentage:.2f}%' if percentage >= .005 else '&lt;0.01%'
    label = (f'<span class="pixel-rate" data-changed="{changed}">{rate} changed · {changed:,} px</span>'
             ' <label class="pin"><input class="diff-pin" type="checkbox">Show boxes</label>')
    # Link neighboring glyphs within a label while keeping separate rows apart.
    groups, _ = ndimage.label(ndimage.maximum_filter(mask, size=(5, 11)), np.ones((3, 3)))
    rects = []
    for y, x in ndimage.find_objects(groups):
        rects.append(f'<rect x="{x.start}" y="{y.start}" width="{x.stop-x.start}" height="{y.stop-y.start}"/>')
    svg = f'<svg aria-hidden="true" viewBox="0 0 {width} {height}" preserveAspectRatio="none">' + ''.join(rects) + '</svg>'
    return label, svg


def annotate(page, root):
    """Accept only the project's two-image markup. Fail on missing or ambiguous input."""
    root = root.resolve()

    def pixels(src):
        path = (root / html.unescape(src)).resolve()
        if not path.is_relative_to(root):
            raise ValueError("Image outside the report")
        with Image.open(path) as image:
            return np.asarray(image.convert("RGBA"))

    def pair(match):
        first, second = match.group().split('</figure><figure>')
        urls = re.findall(r'<img [^>]*?src="([^"]+)"', match.group())
        if len(urls) != 2 or second.count('<button ') != 1 or second.count('</figcaption>') != 1:
            raise ValueError("Expected two images and captioned After button")
        label, svg = compare(*map(pixels, urls))
        second = second.replace('</figcaption>', ' · '+label+'</figcaption>')
        second = second.replace('<button ', '<button class="diff-trigger" ').replace('</button>', svg+'</button>')
        return first + '</figure><figure>' + second

    if 'id="pixel-comparison"' in page:
        raise ValueError("Annotate once, from the original report")
    result, count = re.subn(r'<div class="pair">.*?</div>', pair, page, flags=re.S)
    if not count or count != page.count('<div class="pair">') or '</style>' not in page:
        raise ValueError("Missing or incomplete comparison markup")
    return result.replace('</style>', '</style>'+CSS, 1)


if __name__ == '__main__':
    sys.stdout.write(annotate(sys.stdin.read(), Path(sys.argv[1])))
