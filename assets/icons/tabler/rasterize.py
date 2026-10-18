"""Regenerate portable alpha-mask PNGs from the pinned, licensed SVG subset.
Requires CairoSVG for authoring only; packaged UI assets have no such dependency.
"""
from pathlib import Path
import json
import cairosvg
root=Path(__file__).resolve().parent
catalog=json.loads((root/'catalog.json').read_text())
for icon in catalog['icons']:
    # CairoSVG resolves currentColor to black; icon rendering uses alpha only.
    cairosvg.svg2png(url=str(root/'svg'/(icon['name']+'.svg')),write_to=str(root/'png'/(icon['name']+'.png')),output_width=64,output_height=64)
print(json.dumps({'type':'result','icons':len(catalog['icons']),'pixels':64}))
