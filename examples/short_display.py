"""Shared page-wide button sizing and the 480 × 220 navigation rail."""

EXTENSION = 'smoothie-control:short-display-rail'


def apply_short_display(screen, *, home='home.yaml', icons='icons/', machine_status=True, root=False):
    """Keep authored fitting overrides and reuse the root on short displays."""
    extensions = screen.setdefault('extensions', {})
    extensions.setdefault('smoothie:button-fit', 'page')
    if 'smoothie-control:route-alias' not in extensions:
        extensions[EXTENSION] = dict(home=home, icons=icons, machine_status=machine_status)
        if root:
            # The interface's root screen: its footer actions replace Back and Home in the rail.
            extensions[EXTENSION]['root'] = True
