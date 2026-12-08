"""Opt packaged screens into the shared layout for the 480 × 220 display."""

EXTENSION = 'smoothie-control:short-display-rail'


def apply_short_display(screen, *, home='home.yaml', icons='icons/', machine_status=True, root=False):
    """Reuse the active authored root without duplicating it in the document."""
    extensions = screen.setdefault('extensions', {})
    if 'smoothie-control:route-alias' not in extensions:
        extensions[EXTENSION] = dict(home=home, icons=icons, machine_status=machine_status)
        if root:
            # The interface's root screen: its footer actions replace Back and Home in the rail.
            extensions[EXTENSION]['root'] = True
