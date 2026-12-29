# Historical screen authoring only. Do not run or import. Edit the saved YAML and its size variants directly.
"""Shared warning for screens that report position freshness."""

TITLE = 'Position data is stale'


def position_freshness_callout(text, validity_fields):
    """Warn when at least one displayed position is stale."""
    bar = text(TITLE)
    bar.update(visible_when=' || '.join(f'({field} ?? "") == "stale"' for field in validity_fields),
               max_lines=2, wrap='word')
    bar['layout'].update(padding=6)
    bar['style'].update(background='#ffb15e', foreground='#281605')
    return bar
