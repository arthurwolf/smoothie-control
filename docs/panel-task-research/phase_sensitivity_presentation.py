"""Present all phase alternatives without treating them as additive demand."""
import argparse
import html
import json
from pathlib import Path
import re

from phase_sensitivity import generate


START = '<!-- phase-sensitivity:start -->'
END = '<!-- phase-sensitivity:end -->'


def render(data):
    def text(value):
        return html.escape(str(value), quote=True)

    def interval(pair):
        return '–'.join(format(value, '.6g') for value in pair)

    sections = []
    for task in data['tasks']:
        roots = []
        for root in task['roots']:
            recurring = root['recurring']
            rows = []
            for scenario in recurring['scenarios']:
                for phase, part in scenario['phase_slices'].items():
                    rows.append('<tr>' + ''.join('<td>' + text(value) + '</td>' for value in (
                        scenario['id'], phase, format(part['share'], '.6g'),
                        interval(part['frequency']), interval(part['panel_minutes']))) + '</tr>')
            episode = root['commissioning']
            commissioning = text(episode['status'])
            if episode['status'] == 'explicit-existing-assumption':
                commissioning += ('; occurrences/episode ' + text(interval(episode['commissioning_episode_count']))
                                  + '; panel minutes/episode ' + text(interval(episode['expected_panel_minutes'])))
            roots.append('<details><summary>' + text(root['machine_id'] + ' / ' + root['profile_id'])
                         + '</summary><p>Monthly root: occurrences ' + text(interval(recurring['root_totals']['frequency']))
                         + '; panel minutes ' + text(interval(recurring['root_totals']['panel_minutes']))
                         + '. Commissioning: ' + commissioning + '.</p>'
                         + '<div style="overflow-x:auto"><table><thead><tr><th>Alternative</th><th>Phase</th>'
                         + '<th>Share</th><th>Occurrences / 30 days</th><th>Panel minutes / 30 days</th>'
                         + '</tr></thead><tbody>' + ''.join(rows) + '</tbody></table></div></details>')
        sections.append('<details><summary>' + text(task['task_id']) + ' — ' + str(len(task['roots']))
                        + ' machine/profile roots</summary>' + ''.join(roots) + '</details>')
    return ('<section class="findings"><h2>Conserved phase-demand sensitivity</h2>'
            '<p><strong>Analytical alternatives, not measured usage. No preferred split is selected.</strong> '
            'Each alternative divides one existing monthly task envelope across phases. '
            'Read one alternative at a time: never sum alternatives, machines, profiles or these estimates with composite totals. '
            'Per-occurrence duration and panel fraction are shared assumptions across phases. '
            'A zero share is a scenario choice, not evidence that a task or screen is inapplicable. '
            'Commissioning is separate; missing episode counts remain unknown. '
            'These calculations do not supply routes or complete screen-importance scores.</p>'
            '<p>' + str(data['summary']['tasks']) + ' tasks; '
            + str(data['summary']['recurring_roots']) + ' recurring roots; '
            + str(data['summary']['joint_phase_scenarios']) + ' alternative vectors. '
            '<a href="panel-task-research/phase-sensitivity.json">Inspect every input and phase slice</a>.</p>'
            + ''.join(sections) + '</section>')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--verify-only', action='store_true')
    args = parser.parse_args()
    folder = Path(__file__).resolve().parent
    data = generate(folder)
    assert json.loads((folder / 'phase-sensitivity.json').read_text()) == data, 'Phase sensitivity data stale'
    document = folder.parent / 'panel-task-research.html'
    source = document.read_text()
    section = START + render(data) + END
    if args.verify_only:
        assert source.count(START) == source.count(END) == 1 and section in source, 'Phase presentation stale'
    else:
        if START in source:
            source, count = re.subn(re.escape(START) + '.*?' + re.escape(END), lambda _: section, source, flags=re.S)
            assert count == 1
        else:
            anchor = '<main id="research-app">'
            assert source.count(anchor) == 1
            source = source.replace(anchor, section + anchor)
        document.write_text(source)
    print(json.dumps({'type': 'result', 'phase_presentation': 'verified' if args.verify_only else 'generated',
                      'rendering': 'unverified; browser access boundary unchanged', **data['summary']}))


if __name__ == '__main__':
    main()
