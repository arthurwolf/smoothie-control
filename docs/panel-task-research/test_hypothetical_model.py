"""Synthetic end-to-end conservation checks; no behavioural observations."""
import copy
import json
import tempfile
from pathlib import Path
import unittest
from unittest.mock import patch

from hypothetical_model import generate_hypothetical_model, INPUT_FILES, _branches


class HypotheticalModelTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory(dir='/media/arthur/tmp/smoothie-panel-task-research-20261018')
        self.addCleanup(self.temp.cleanup)
        self.folder = Path(self.temp.name)
        for name in INPUT_FILES:
            (self.folder / name).write_text('{}')
        self.records = [self.record('a', 'component-a', 'glance'),
                        self.record('b', 'component-b', 'edit')]
        self.configuration = dict(configuration_id='panel:reference', interface_id='panel',
                                  machine_id='fdm', eligible_state_ids=['panel:a', 'panel:b'], assumptions=[])
        self.episodes = [self.episode('day-to-day'), self.episode('debugging'), self.episode('setup')]

    def record(self, name, component, role, **extra):
        return dict(interface_id='panel', screen_id=name, state_id='panel:' + name,
                    entity_status='assumed_state', attention_owner_id='panel', task_ids=['task'],
                    component_id=component, role=role, relationship='distinct state',
                    caller_state_ids=[], **extra)

    def episode(self, phase):
        row = dict(task_id='task', machine_id='fdm', profile_id='prototype', phase=phase,
                   owner_id='canonical:task', frequency=[2, 4, 6], active_minutes=[1, 2, 3],
                   panel_fraction=[.5, .5, .5], horizon_unit='day', horizon_length=30)
        if phase == 'setup':
            row.update(frequency=[1, 1, 1], horizon_unit='commissioning_episode', horizon_length=1)
        else:
            row.update(recurring_root_id='task:fdm:prototype', root_frequency=[4, 8, 12],
                       phase_share=.5, phase_simplex_vertices=[{'day-to-day': 1, 'debugging': 0},
                                                             {'day-to-day': 0, 'debugging': 1}])
        return row

    def generate(self, source_result=None):
        states = dict(records=self.records, configurations=[self.configuration], summary={})
        owners = dict(episodes=self.episodes, decisions=[], summary={})
        with (
            patch('hypothetical_model.resolve_hypothetical_states', return_value=states),
            patch('hypothetical_model.resolve_hypothetical_owners', return_value=owners),
            patch('hypothetical_model.compile_waterjet_source', return_value={'scenarios': []} if source_result is None else source_result),
        ):
            return generate_hypothetical_model(self.folder)

    def test_source_timelines_enter_result_without_changing_screen_scopes(self):
        baseline = self.generate()
        timelines = [dict(machine_id='waterjet', source_model_id='wazer_v7_ownership_v1',
                          phase=phase, actions=[])
                     for phase in ('setup', 'day-to-day', 'debugging', 'maintenance')]
        source = dict(scenarios=[dict(timelines=timelines)])
        changed = self.generate(source)
        self.assertEqual(changed['scopes'], baseline['scopes'])
        self.assertEqual(changed['accounting_audit'], baseline['accounting_audit'])
        self.assertEqual(changed['records'], baseline['records'])
        self.assertEqual(changed['configurations'], baseline['configurations'])
        self.assertEqual(changed['timelines'], baseline['timelines'] + source['scenarios'][0]['timelines'])
        self.assertEqual(changed['source_model'], source)
        self.assertEqual(changed['summary']['source_scenario_count'], 1)

    def scope(self, result, phase='day-to-day', owner='panel'):
        return next(s for s in result['scopes'] if s['scope']['phase'] == phase
                    and s['scope']['attention_owner_id'] == owner)

    def test_components_weight_before_equal_view_selection(self):
        result = self.generate()
        scope = self.scope(result)
        rows = {r['record_key']: r for r in scope['results']}
        self.assertAlmostEqual(rows['panel/a']['attention_minutes'], .8)
        self.assertAlmostEqual(rows['panel/b']['attention_minutes'], 3.2)
        self.assertEqual(rows['panel/a']['state_use_episodes'], 4)
        self.records.append(self.record('b2', 'component-b', 'edit'))
        self.configuration['eligible_state_ids'].append('panel:b2')
        rows = {r['record_key']: r for r in self.scope(self.generate())['results']}
        self.assertAlmostEqual(rows['panel/a']['attention_minutes'], .8)
        self.assertAlmostEqual(rows['panel/b']['attention_minutes'], 1.6)
        self.assertAlmostEqual(rows['panel/b2']['attention_minutes'], 1.6)
        self.assertEqual(rows['panel/b']['state_use_episodes'], 2)

    def test_recurring_raw_aggregate_and_setup_units(self):
        result = self.generate()
        daily = self.scope(result)
        steady = self.scope(result, 'steady-state')
        setup = self.scope(result, 'setup')
        for key in ('state_use_episodes', 'attention_minutes'):
            self.assertAlmostEqual(steady['results'][0][key], 2 * daily['results'][0][key])
        self.assertEqual(setup['scope']['horizon_unit'], 'commissioning_episode')
        self.assertNotEqual(setup['scope']['comparator_id'], steady['scope']['comparator_id'])
        vertices = {c['case_id']: c for c in steady['case_results']}
        self.assertAlmostEqual(vertices['phase-vertex:day-to-day']['demand']['panel/a']['attention_minutes'],
                               vertices['reference']['demand']['panel/a']['attention_minutes'])

    def test_zero_panel_attention_retains_work_without_screen_visits(self):
        # An off-machine episode still consumes active time, but its task link
        # must not manufacture panel encounters or importance.
        for episode in self.episodes:
            episode['panel_fraction'] = [0, 0, 0]
        result = self.generate()
        for scope in result['scopes']:
            for row in scope['results']:
                self.assertEqual(row['state_use_episodes'], 0)
                self.assertEqual(row['attention_minutes'], 0)
                self.assertEqual(row['score'], 0)
        reference = next(a for a in result['accounting_audit']
                         if a['phase'] == 'day-to-day' and a['case_id'] == 'reference')
        self.assertEqual(reference['ui_budget_minutes'], 0)
        self.assertEqual(reference['other_unclassified_active_minutes'], 8)

    def test_unmatched_owner_residual_and_explicit_nonuse(self):
        self.records[1]['task_ids'] = ['other-task']
        self.episodes.append({**self.episode('day-to-day'), 'task_id': 'unmatched', 'owner_id': 'canonical:unmatched',
                              'root_frequency':[2,4,6], 'phase_share':1,
                              'phase_simplex_vertices':[{'day-to-day':1}]})
        result = self.generate()
        row = next(r for r in self.scope(result)['results'] if r['record_key'] == 'panel/b')
        self.assertEqual(row['status'], 'explicit_zero')
        self.assertTrue(row['explicit_nonuse_reason'])
        audit = next(a for a in result['accounting_audit'] if a['phase']=='day-to-day' and a['case_id']=='reference')
        self.assertAlmostEqual(audit['ui_budget_minutes'], 8)
        self.assertAlmostEqual(audit['unresolved_attention_minutes'], 4)

    def test_external_owner_partitions_one_budget(self):
        self.records[1]['attention_owner_id'] = 'external-phone-computer'
        result = self.generate()
        native = self.scope(result)['results'][0]['attention_minutes']
        external = self.scope(result, owner='external-phone-computer')['results'][0]['attention_minutes']
        self.assertAlmostEqual(native + external, 4)
        audit = next(a for a in result['accounting_audit'] if a['phase']=='day-to-day' and a['case_id']=='reference')
        self.assertAlmostEqual(sum(audit['attention_minutes_by_owner'].values()), 4)

    def test_alias_and_physical_do_not_add_demand(self):
        alias = copy.deepcopy(self.records[0]);alias.update(screen_id='crop', entity_status='alias', alias_of='panel:a')
        self.records.append(alias)
        physical = self.record('hardware', 'physical', 'glance');physical['entity_status']='physical_reference'
        self.records.append(physical)
        result = self.generate()
        rows = {r['record_key']:r for r in self.scope(result)['results']}
        self.assertEqual(rows['panel/crop']['status'], 'alias')
        self.assertIsNone(rows['panel/crop']['score'])
        self.assertIsNone(rows['panel/hardware']['score'])
        self.assertAlmostEqual(rows['panel/a']['attention_minutes'], .8)

    def test_caller_and_duplicate_owner_guards(self):
        self.records[1].update(relationship='caller-dependent surface', caller_state_ids=['panel:missing'])
        result = self.generate()
        self.assertEqual(self.scope(result)['results'][1]['status'], 'explicit_zero')
        self.episodes.append(copy.deepcopy(self.episodes[0]))
        with self.assertRaises(ValueError):
            self.generate()

    def test_timelines_keep_owner_triples_and_separate_units(self):
        result = self.generate()
        self.assertEqual(len(result['timelines']), 3)
        setup = next(t for t in result['timelines'] if t['phase']=='setup')
        self.assertEqual(setup['horizon_unit'], 'commissioning_episode')
        self.assertEqual(setup['actions'][0]['frequency'], [1, 1, 1])
        self.assertEqual(setup['actions'][0]['active_minutes'], [1, 2, 3])

    def test_hp7570_reset_sequence_shares_clear_buffer_component(self):
        # Retained HP7570 semantics: reset-in is caller-dependent on
        # clear-buffer; both own the recovery component and same task episode.
        clear = self.record('clear-buffer', 'recovery', 'edit')
        reset = self.record('reset-in', 'recovery', 'glance')
        reset.update(relationship='caller-dependent surface', caller_state_ids=['panel:clear-buffer'])
        self.records = [clear, reset]
        self.configuration['eligible_state_ids'] = ['panel:clear-buffer', 'panel:reset-in']
        result = self.generate()
        rows = {r['screen_id']:r for r in self.scope(result)['results']}
        self.assertEqual(rows['clear-buffer']['state_use_episodes'], 4)
        self.assertEqual(rows['reset-in']['state_use_episodes'], 2)
        self.assertAlmostEqual(rows['clear-buffer']['attention_minutes'], 3.6)
        self.assertAlmostEqual(rows['reset-in']['attention_minutes'], .4)
        audit = next(a for a in result['accounting_audit'] if a['phase']=='day-to-day' and a['case_id']=='reference')
        self.assertAlmostEqual(audit['allocated_attention_minutes'], audit['ui_budget_minutes'])

    def test_retained_hp7570_caller_bundle(self):
        authored = json.loads(Path(__file__).with_name('hypothetical-state-assumptions.json').read_text())
        records = [r for r in authored['records']
                   if r['interface_id']=='plotter-hp-7570a-draftpro-pushbutton-led-panel-1986'
                   and r['screen_id'] in ('clear-buffer', 'reset-in')]
        self.assertEqual(len(records), 2)
        self.assertEqual(len({r['component_id'] for r in records}), 1)
        branches = _branches(records, False)
        reset = next(r for r in records if r['screen_id']=='reset-in')
        clear = next(r for r in records if r['screen_id']=='clear-buffer')
        reset_key = reset['interface_id'] + '/' + reset['screen_id']
        clear_key = clear['interface_id'] + '/' + clear['screen_id']
        reset_probability = 0
        for branch in branches:
            if reset_key in branch['active_state_keys']:
                self.assertIn(clear_key, branch['active_state_keys'])
                reset_probability += branch['probability']
            self.assertAlmostEqual(sum(a['share'] for a in branch['attention_allocations'])
                                   + branch['unresolved_ui_share'], 1)
        self.assertEqual(reset_probability, .5)

    def test_excluded_hold_preserves_unresolved_reason(self):
        held = self.record('ambiguous', 'unknown', 'read')
        held.update(entity_status='hold', rationale='Model identity requires disambiguation.')
        self.records.append(held)
        row = next(r for r in self.scope(self.generate())['results'] if r['screen_id']=='ambiguous')
        self.assertEqual(row['status'], 'unresolved')
        self.assertEqual(row['reason'], 'Model identity requires disambiguation.')
        self.assertIsNone(row['score'])

    def test_specific_authored_nonuse_reason_is_preserved(self):
        passive = self.records[1]
        passive.update(task_ids=[], participation='explicit_nonuse',
                       explicit_nonuse_reason='Hypothetical passive startup display: no active attention allocated; actual use unknown.')
        result = self.generate()
        for scope in result['scopes']:
            row = next(r for r in scope['results'] if r['screen_id']=='b')
            self.assertEqual(row['status'], 'explicit_zero')
            self.assertEqual(row['explicit_nonuse_reason'], passive['explicit_nonuse_reason'])
            self.assertEqual(row['attention_minutes'], 0)

    def test_invalid_owner_contexts_fail_closed(self):
        self.configuration['machine_id']='misspelled'
        with self.assertRaises(ValueError):
            self.generate()
        self.configuration['machine_id']='fdm'
        self.episodes[0]['frequency']=[2,5,6]
        with self.assertRaises(ValueError):
            self.generate()
        self.episodes[0]['frequency']=[False,4,6]
        with self.assertRaises(ValueError):
            self.generate()

    def test_determinism_and_fixed_profile_denominators(self):
        self.assertEqual(self.generate(), self.generate())
        self.episodes += [{**r, 'profile_id':'production', 'frequency':[20,40,60],
                           'root_frequency':[40,80,120]} for r in self.episodes.copy()]
        result = self.generate()
        rows = [s for s in result['scopes'] if s['scope']['phase']=='day-to-day']
        self.assertEqual(rows[0]['frequency_log_denominator'], rows[1]['frequency_log_denominator'])


if __name__ == '__main__':
    unittest.main()
