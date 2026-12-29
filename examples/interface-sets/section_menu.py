# Historical screen authoring only. Do not run or import. Edit the saved YAML and its size variants directly.
"""Side menu of the large workspace layout: icon entries, current section marked, divider beside it."""

# (label, destination page, icon)
SECTIONS = (
    ('Job', 'job', 'list-details'),
    ('Coordinates', 'axis-info', 'focus-2'),
    ('Motion', 'motion', 'arrows-move'),
    ('Settings', 'settings', 'settings'),
)

SECTION_PAGES = {destination for _, destination, _ in SECTIONS}
# Pages whose generator parents do not lead to their section. Home, Status, Alarms and More
# controls belong to none.
SECTION_ROOTS = {
    **dict.fromkeys((
        'jobs', 'job-review', 'job-recovery', 'cancel-confirm', 'live-job-time'), 'job'),
    **dict.fromkeys(('work-offset', 'coordinate-system', 'zero-work-origin', 'observe-axis'), 'axis-info'),
    **dict.fromkeys(('move-axis', 'motion-step-menu'), 'motion'),
    'discovery': 'settings',
    **dict.fromkeys(('status', 'alarms', 'extensions')),
}


def current_section(page, parents):
    """The menu section a page belongs to, following its parents; None when it is in none."""
    seen = set()
    while page and page not in seen:
        if page in SECTION_PAGES:
            return page
        if page in SECTION_ROOTS:
            return SECTION_ROOTS[page]
        seen.add(page)
        page = parents.get(page)
    return None


def section_menu_links(page, parents, destinations):
    """Return menu_link nodes for the listed destinations, marking the page's section."""
    current = current_section(page, parents)
    return [
        {
            'kind': 'menu_link',
            'text': label,
            'icon': f'icons/{icon}.png',
            'variant': 'current' if destination == current else 'normal',
            'events': {'activate': [] if page == destination else [{'kind': 'navigate', 'target': destination + '.yaml', 'mode': 'push'}]},
        }
        for label, destination, icon in SECTIONS
        if destination in destinations
    ]


def section_divider():
    """The vertical rule between the side menu and the page content."""
    return {'kind': 'divider', 'orientation': 'vertical', 'size': 'medium',
            'layout': {'shrink': 0}}


def marked_choice(choice, selected):
    """Pair a selector button with a filled twin shown while it is the current choice.

    A disabled button reads as unavailable, so the current choice is an accent button that does
    nothing when pressed. Being a button, it keeps the size, text and icon of its neighbours.
    """
    shown = choice.get('visible_when')
    current = {key: value for key, value in choice.items() if key != 'enabled_when'}
    current['layout'] = dict(choice['layout'])
    current['style'] = {**choice['style'], 'background': 'accent', 'foreground': 'on_accent'}
    current['a11y'] = {'label': choice['a11y']['label'] + ', current'}
    current['events'] = {'activate': []}
    current['visible_when'] = f'({selected}) ?? false' if not shown else f'(({selected}) ?? false) && ({shown})'
    hidden = f'!(({selected}) ?? false)'
    choice['visible_when'] = hidden if not shown else f'({shown}) && {hidden}'
    return [choice, current]
