# Historical screen authoring only. Do not run or import. Edit the saved YAML and its size variants directly.
"""Read-only, data-driven probe illustrations for the shared canvas renderer.

The caller supplies a binding prefix, e.g. screen.preview. Coordinates are
projected into 120 x 100 by the shared engine. Update the data, not the node
definition. A missing layer draws nothing. No timer or machine action is owned
by the picture. Keep measured quantities and Stop outside this node.
"""
import re


def probe_preview(source, *, node_id='probe_preview', label='Probe measurement'):
    """Build a bounded canvas for setup diagrams, live observations or results.

    Flat numeric arrays, in painter order:
      faces: x1,y1,x2,y2,x3,y3 per triangle
      hatch, edges, path: x1,y1,x2,y2 per segment (pre-clip hatching)
      holes: cx,cy,rx,ry per opening
      sphere: cx,cy,r only when fully resolved
      contacts: x,y per accepted contact
      tip: x,y only for a valid observation
    Oversized or incomplete layers are rejected as a unit. The producer owns
    simplification, finite coordinates, viewport bounds and observation age.
    """
    if not re.fullmatch(r'(?:screen|session|machine)(?:\.[a-zA-Z_]\w*)+', source):
        raise ValueError('Expected a binding path for the probe preview')

    def layer(key, stride, capacity, make_items):
        field = f'{source}.{key}'
        size = f'(len({field}) ?? 0)'
        valid = f'{size} <= {capacity * stride} && mod({size}, {stride}) == 0'

        def coord(index):
            return f'=at({field}, i * {stride} + {index})'

        return {'kind': 'repeat', 'var': 'i',
                'count': f'={valid} ? {size} / {stride} : 0',
                'items': make_items(coord)}

    def vertices(coord, count):
        return [{'x': coord(2*i), 'y': coord(2*i+1)} for i in range(count)]

    def segments(key, count, colour, width):
        return layer(key, 4, count, lambda c: [
            dict(kind='line', points=vertices(c, 2), color=colour, width=width)])

    def sphere(c):
        # Offset nested discs use the circle fast path on the panel.
        return [dict(kind='circle', x=c(0)+f' - {offset} * '+c(2)[1:],
                     y=c(1)+f' - {offset} * '+c(2)[1:],
                     radius=c(2)+f' * {scale}', fill=colour)
                for offset, scale, colour in (
                    (0, 1, '#316579'), (.08, .87, '#468a99'), (.16, .69, '#65aeb6'),
                    (.24, .48, '#90cdd0'), (.32, .25, '#bde7e4'), (.39, .09, '#efffff'))]

    def stylus(c):
        return [{'kind': 'group', 'transform': {'translate': [c(0), c(1)]}, 'draw': [
            dict(kind='rect', x=-.65, y=-17, width=1.3, height=17, fill='#b9dbe6'),
            dict(kind='rect', x=-3, y=-21, width=6, height=5, fill='#7693a5'),
            dict(kind='rect', x=-4, y=-32, width=8, height=12, fill='#455f74'),
            dict(kind='rect', x=-4, y=-23, width=8, height=1.5, fill='#65e8c1'),
            dict(kind='circle', x=0, y=0, radius=2.6, fill='#ea2857'),
            dict(kind='circle', x=-.8, y=-.9, radius=.8, fill='#fff4f8')]}]

    return {'id': node_id, 'kind': 'canvas', 'view_box': [0, 0, 120, 100],
            'fit': 'meet', 'a11y': {'label': label},
            'layout': {'grow': 1, 'basis': 0},
            'draw': [
                layer('faces', 6, 72, lambda c: [
                    dict(kind='triangle', points=vertices(c, 3), fill='#41697b')]),
                segments('hatch', 32, 'warning', .65),
                layer('holes', 4, 24, lambda c: [
                    dict(kind='ellipse', x=c(0), y=c(1), rx=c(2), ry=c(3), fill='background')]),
                layer('sphere', 3, 1, sphere),
                segments('edges', 64, 'success', 1.1),
                segments('path', 12, 'warning', 1),
                layer('contacts', 2, 96, lambda c: [
                    dict(kind='circle', x=c(0), y=c(1), radius=1.5, fill='success')]),
                layer('tip', 2, 1, stylus)]}
