#!/usr/bin/env python3
"""Author labelled vector teaching plates; these are schematics, not captures."""
from pathlib import Path
from html import escape

OUTPUT = Path(__file__).resolve().parents[1] / 'assets' / 'diagrams'
INK, MUTED, LINE = '#e7eef6', '#a8bbcf', '#34495e'
TEAL, BLUE, GOLD, RED = '#64ddc3', '#91caff', '#f3c879', '#f497a5'


class Plate:
    def __init__(self, name, title, subtitle, height=820):
        self.name, self.height = name, height
        self.parts = [f'<svg xmlns="http://www.w3.org/2000/svg" width="1100" height="{height}" viewBox="0 0 1100 {height}" role="img" aria-labelledby="title description">',
                      f'<title id="title">{escape(title)}</title><desc id="description">{escape(subtitle)}. Illustrated explanatory schematic, not a runtime screenshot.</desc>',
                      '<defs><pattern id="grid" width="32" height="32" patternUnits="userSpaceOnUse"><path d="M32 0H0V32" fill="none" stroke="#203040" stroke-width=".6"/></pattern><marker id="arrow" viewBox="0 0 10 10" refX="9" refY="5" markerWidth="7" markerHeight="7" orient="auto-start-reverse"><path d="M0 0 10 5 0 10" fill="none" stroke="#a8bbcf" stroke-width="1.5"/></marker></defs>',
                      f'<rect width="1100" height="{height}" rx="18" fill="#101923"/><rect width="1100" height="{height}" fill="url(#grid)"/>']
        self.text(36, 43, 'SMOOTHIE CONTROL / VISUAL FIELD GUIDE', 13, TEAL, mono=True)
        self.text(36, 86, title, 31, INK, bold=True)
        self.text(36, 119, subtitle, 17)
        self.line(36, 144, 1064, 144)

    def text(self, x, y, content, size=18, color=MUTED, bold=False, mono=False):
        family = 'ui-monospace,Consolas,monospace' if mono else 'Inter,Segoe UI,Arial,sans-serif'
        for index, text in enumerate(content.split('\n')):
            self.parts.append(f'<text x="{x}" y="{y+index*(size+9)}" fill="{color}" font-family="{family}" font-size="{size}" font-weight="{700 if bold else 400}">{escape(text)}</text>')

    def line(self, x1, y1, x2, y2, color=LINE, dashed=False, arrow=False):
        self.parts.append(f'<path d="M{x1} {y1} L{x2} {y2}" stroke="{color}" stroke-width="2" fill="none"'+(' stroke-dasharray="6 7"' if dashed else '')+(' marker-end="url(#arrow)"' if arrow else '')+'/>')

    def box(self, x, y, w, h, title='', detail='', color=TEAL, fill='#172634'):
        self.parts.append(f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="10" fill="{fill}" stroke="{color}" stroke-width="1.5"/>')
        if title: self.text(x+18, y+31, title, 20, color, bold=True)
        if detail: self.text(x+18, y+61, detail, 16)

    def badge(self, x, y, number, color=TEAL):
        self.parts.append(f'<circle cx="{x}" cy="{y}" r="16" fill="#101923" stroke="{color}" stroke-width="2"/>')
        self.text(x-5, y+6, str(number), 17, color, bold=True)

    def finish(self, note):
        self.line(36, self.height-65, 1064, self.height-65)
        self.text(36, self.height-33, note, 15)
        self.parts.append('</svg>')
        OUTPUT.mkdir(parents=True, exist_ok=True)
        (OUTPUT / f'{self.name}.svg').write_text('\n'.join(self.parts)+'\n')


def anatomy():
    p = Plate('exploded-page', 'One page, six nodes', 'Three tree-depth layers: siblings share a plane; branches lead to their own children.', 1000)
    # Elevation represents tree depth. Siblings occupy one common plane;
    # connectors represent parentage, never paint order or screen geometry.
    p.text(48, 188, 'THREE DEPTHS · ONE BRANCHING TREE', 15, TEAL, mono=True)
    p.line(315, 785, 315, 715, MUTED, dashed=True)
    p.line(140, 715, 490, 715, MUTED, dashed=True)
    for x in (140, 315, 490):
        p.line(x, 715, x, 606, MUTED, dashed=True, arrow=True)
    p.line(315, 540, 315, 450, GOLD, dashed=True)
    p.line(250, 450, 380, 450, GOLD, dashed=True)
    for x in (250, 380):
        p.line(x, 450, x, 368, GOLD, dashed=True, arrow=True)

    def depth_plane(y, label, color):
        p.text(48, y-24, label, 15, color, mono=True)
        p.parts.append(f'<path d="M40 {y+96} L120 {y} H580 L500 {y+96}Z" fill="#203447" fill-opacity=".72" stroke="{color}" stroke-width="1.5"/>')
        p.parts.append(f'<path d="M40 {y+96} V{y+112} H500 V{y+96} M500 {y+112} L580 {y+16} V{y}" fill="#152432" stroke="{color}"/>')

    def part(x, y, width, number, node, kind, content, color):
        p.box(x, y, width, 66, color=color, fill='#152432')
        p.badge(x+14, y+13, number, color)
        p.text(x+36, y+20, node, 15, color, bold=True)
        p.text(x+12, y+43, kind, 12)
        if content: p.text(x+12, y+60, content, 13, INK)

    depth_plane(270, 'DEPTH 2 · CHILDREN OF readings (3)', GOLD)
    part(195, 302, 110, 4, 'caption', 'text', 'Target', GOLD)
    part(325, 302, 110, 5, 'reading', 'value', '200', GOLD)
    depth_plane(510, 'DEPTH 1 · THREE SIBLINGS IN page (1)', TEAL)
    part(70, 540, 140, 2, 'heading', 'text', 'Workshop', BLUE)
    part(245, 540, 140, 3, 'readings', 'container', 'owns 4 and 5', GOLD)
    part(420, 540, 140, 6, 'ready', 'button', 'Mark ready', TEAL)
    depth_plane(750, 'DEPTH 0 · THE ROOT', MUTED)
    p.box(92, 785, 445, 68, color=MUTED, fill='#152432')
    p.badge(116, 815, 1, MUTED)
    p.text(148, 816, 'page · container', 21, INK, bold=True)
    p.text(148, 840, 'owns the three siblings on depth 1', 15)
    p.text(48, 902, 'Side by side = shared depth. Lines = parentage.', 17, INK)
    p.line(590, 180, 590, 910)
    p.text(640, 188, 'PARENT → CHILD TREE', 15, TEAL, mono=True)
    tree = [(0, 1, 'page', 'container'), (1, 2, 'heading', 'text'), (1, 3, 'readings', 'container'), (2, 4, 'caption', 'text'), (2, 5, 'reading', 'value'), (1, 6, 'ready', 'button')]
    for index, (depth, number, node, kind) in enumerate(tree):
        y = 230+index*43; x = 665+depth*30
        if depth: p.line(x-25, y-20, x-25, y, LINE); p.line(x-25, y, x-18, y)
        p.badge(x, y, number, GOLD if number in (3, 4, 5) else TEAL)
        p.text(x+25, y+6, f'{node} : {kind}', 17, INK, mono=True)
    p.text(640, 533, 'ASSEMBLED SCHEMATIC', 15, TEAL, mono=True)
    p.box(680, 559, 340, 332, color=MUTED, fill='#111e2a')
    p.badge(698, 579, 1)
    p.box(708, 604, 284, 53, 'Workshop', color=BLUE); p.badge(976, 613, 2, BLUE)
    p.box(708, 681, 284, 88, color=GOLD); p.badge(976, 691, 3, GOLD)
    p.badge(729, 723, 4, GOLD); p.text(751, 730, 'Target', 18)
    p.badge(864, 723, 5, GOLD); p.text(886, 731, '200', 25, INK, bold=True)
    p.box(708, 793, 284, 59, 'Mark ready', color=TEAL); p.badge(976, 806, 6)
    p.finish('Depth planes explain the tree, not screen coordinates, z order or absolute positioning.')


def allocation():
    p = Plate('layout-budget', 'Where the pixels go', 'A 360-pixel row: subtract padding, gaps and fixed controls before growing the value.', 770)
    p.text(40, 198, '360 px OUTER WIDTH', 18, INK, bold=True)
    p.line(44, 226, 1056, 226, MUTED, arrow=True)
    x = 44; scale = 1012/360
    segments = [(12, '12', 'padding', LINE), (72, '72', 'label', BLUE), (8, '8', 'gap', LINE), (184, '184', 'value · grow: 1', TEAL), (8, '8', 'gap', LINE), (64, '64', 'Edit', GOLD), (12, '12', 'padding', LINE)]
    for width, value, label, color in segments:
        p.box(x, 256, width*scale, 104, color=color, fill='#172634')
        if width>20:
            p.text(x+16, 299, value+' px', 24, color, bold=True)
            p.text(x+16, 331, label, 16)
        else:
            p.text(x+1, 392, value, 15, MUTED)
        x+=width*scale
    p.box(44, 437, 1012, 98, '360 − (12 + 12) − (8 + 8) − 72 − 64 = 184', 'Outer width − padding − gaps − fixed children = growing region.', BLUE)
    p.box(44, 572, 310, 99, 'LABEL', 'width: 72\nshrink: 0', BLUE)
    p.box(395, 572, 310, 99, 'VALUE', 'basis: 0 · grow: 1\nmin_width: 0', TEAL)
    p.box(746, 572, 310, 99, 'EDIT BUTTON', 'width: 64 · height: 44\nshrink: 0', GOLD)
    p.finish('Illustrative allocation for the YAML row above; actual text measurement and rounding are host-dependent.')


def expansion():
    p = Plate('component-expansion', 'A component is a recipe', 'Authored library nodes expand into ordinary primitive parts before layout and painting.', 870)
    p.box(40, 190, 310, 223, 'YOU AUTHOR', 'id: material\nkind: chip\nclosable: true\nbindings:\n  text: session.material', BLUE)
    p.line(355, 299, 428, 299, MUTED, arrow=True)
    p.box(438, 190, 260, 223, 'HOST REGISTRY', 'Props and defaults\nTemplate and slots\nVariants and sizes\nPart style defaults', GOLD)
    p.line(705, 299, 786, 299, MUTED, arrow=True)
    p.box(797, 190, 263, 223, 'DECODE + EXPAND', 'Validate author input\nGenerate unique IDs\nPreserve diagnostics\nEnforce node budgets', TEAL)
    p.line(925, 418, 925, 486); p.line(925, 486, 217, 486)
    p.line(217, 486, 217, 496, MUTED, arrow=True)
    p.text(40, 472, 'GENERATED PRIMITIVE TREE', 16, TEAL, mono=True)
    p.box(40, 498, 354, 81, 'material.root', 'container · generated pill', TEAL)
    for y, label, detail, color in [(602, 'material.icon', 'icon · only when icon is supplied', MUTED), (697, 'material.label', 'text · reads session.material', BLUE)]:
        p.line(70, 580, 70, y+40); p.line(70, y+40, 110, y+40)
        p.box(110, y, 380, 76, label, detail, color)
    p.line(395, 539, 562, 539, MUTED, arrow=True)
    p.box(575, 499, 485, 119, 'THE RENDERER SEES PRIMITIVES', 'Component metadata retains kind and part.\nThe renderer does not expand the registry.', GOLD)
    p.line(394, 560, 537, 560); p.line(537, 560, 537, 715); p.line(537, 715, 572, 715, MUTED, arrow=True)
    p.box(575, 657, 485, 116, 'material.close · button', 'Present because closable is true.\nIts component close event uses your actions.', TEAL)
    p.finish('Generated IDs and part names are identities, not authored component: fields. Optional parts depend on props.')


def editor():
    p = Plate('editor-lifetime', 'An edit has two lives', 'Draft interaction and committed screen state are different owners.', 810)
    p.text(42, 194, 'INPUT / UNCOMMITTED DRAFT', 15, BLUE, mono=True)
    p.text(640, 194, 'SCREEN STATE / COMMITTED VALUE', 15, TEAL, mono=True)
    p.line(570, 210, 570, 679, LINE, dashed=True)
    p.box(42, 220, 464, 99, 'Start editing target', 'Type 217 or adjust using the input controls.', BLUE)
    p.line(272, 323, 272, 370, MUTED, arrow=True)
    p.box(42, 381, 464, 100, 'Draft shows 217', 'The editor owns the unfinished value.', BLUE)
    p.line(509, 430, 626, 430, MUTED, arrow=True)
    p.text(522, 397, 'commit', 15, TEAL)
    p.box(640, 381, 417, 100, 'screen.draft_target = 217', 'Commit key follows the node ID: target.', TEAL)
    p.line(847, 485, 847, 541, MUTED, arrow=True)
    p.box(640, 552, 417, 115, 'A binding reads the result', 'unit(screen.draft_target ?? 0,\n     "°C", 0) → 217 °C', TEAL)
    p.line(272, 485, 272, 541, MUTED, arrow=True)
    p.text(290, 522, 'cancel unfinished edit', 15, GOLD)
    p.box(42, 552, 464, 115, 'Discard the unfinished draft', 'Cancel is not a commit.\nIt does not send a heater command.', GOLD)
    p.text(42, 718, 'YAML on SD', 18, MUTED, bold=True)
    p.text(242, 718, 'unchanged', 18, INK)
    p.text(600, 718, 'Machine output', 18, MUTED, bold=True)
    p.text(827, 718, 'not implied', 18, INK)
    p.finish('A local draft is neither telemetry nor persistent printer configuration. Retiring the screen ends its local lifetime.')


def variants():
    p = Plate('variant-tournament', 'Select a tree, do not merge it', 'Example viewport: round · width 360 · height 360 · density 1.', 850)
    p.text(42, 195, 'CANDIDATE ROOT', 15, MUTED, mono=True)
    p.text(529, 195, 'MATCH?', 15, MUTED, mono=True)
    p.text(726, 195, 'PRIORITY', 15, MUTED, mono=True)
    rows=[('A · shape: round', 'yes', '20', TEAL), ('B · max_width: 400', 'yes', '10', BLUE), ('C · min_width: 1100', 'no', '30', MUTED), ('D · shape: round', 'yes', '20', GOLD)]
    for i,(label,match,priority,color) in enumerate(rows):
        y=221+i*96
        p.box(42,y,1016,76,color=color)
        p.text(62,y+46,label,21,color,mono=True)
        p.text(544,y+46,match,21,color,bold=True)
        p.text(754,y+46,priority,21,color,mono=True)
        if i==0:p.text(851,y+46,'WINNER',18,TEAL,bold=True)
        if i==2:p.text(851,y+46,'not eligible',16,MUTED)
        if i==3:p.text(851,y+46,'later tie loses',16,GOLD)
    p.box(42,648,480,109,'NO MATCHING VARIANT?', 'Use the screen’s default root.', BLUE)
    p.box(560,648,498,109,'PRESERVE THE MEANING', 'Same IDs, bindings and actions;\nchange arrangement and geometry.', TEAL)
    p.finish('Inclusive size bounds. Highest matching priority wins; first declaration breaks a tie. One complete root is selected.')


def activation():
    p=Plate('activation-cutaway','Content crosses a verification boundary','Importing a folder is not the same as making its bytes active.',870)
    p.text(42,195,'CANDIDATE / NOT YET ACTIVE',15,BLUE,mono=True)
    p.text(660,195,'VERIFIED REVISION / HOST STORAGE',15,TEAL,mono=True)
    p.line(607,210,607,765,LINE,dashed=True)
    p.box(42,220,484,110,'1 · Manifest inventory','Paths, byte lengths and SHA-256 digests\nidentify the exact package members.',BLUE)
    p.line(284,334,284,374,MUTED,arrow=True)
    p.box(42,386,484,110,'2 · Inspect and decode','Read bytes, verify digests, validate content\nand reject invalid references or budgets.',BLUE)
    p.line(529,440,646,440,MUTED,arrow=True)
    p.text(536,412,'verified',15,TEAL)
    p.box(660,386,398,110,'3 · Publish immutable bytes','Keep the verified revision identifiable.\nDo not edit it in place.',TEAL)
    p.line(859,501,859,553,MUTED,arrow=True)
    p.box(660,565,398,110,'4 · Activate the revision','Switch through the coordinator’s\nhost-owned activation path.',TEAL)
    p.line(284,501,284,553,RED,arrow=True)
    p.box(42,565,484,110,'Failure is a terminal result','Report inspection/publication failure.\nDo not present a half-loaded UI as active.',RED)
    p.box(42,711,1016,83,'RECOVERY ANCHOR','The previous verified revision remains the recovery option.',GOLD)
    p.finish('Browser storage uses IndexedDB; SD provisioning is a separate host procedure. A manifest does not grant machine authority.')


if __name__ == '__main__':
    for author in (anatomy, allocation, expansion, editor, variants, activation): author()
    print('{"type":"summary","infographics":6,"format":"SVG","kind":"authored schematic"}')
