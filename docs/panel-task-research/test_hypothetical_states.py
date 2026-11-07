"""Semantic acceptance checks for the authored retained-state model."""
import unittest
import json
from pathlib import Path
from hypothetical_states import resolve_hypothetical_states, validate_registry

FOLDER = Path(__file__).parent

class RetainedStateTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.model = resolve_hypothetical_states(FOLDER)

    def test_every_retained_identity_has_one_disposition(self):
        records = self.model['records']
        identities={(s['interface_id'],s['screen_id']) for s in json.loads((FOLDER/'source-catalog.json').read_text())['screens']}
        self.assertEqual(len(records), len(identities))
        self.assertEqual({(r['interface_id'],r['screen_id']) for r in records}, identities)
        self.assertEqual(sum(r['entity_status']=='physical_reference' for r in records),11)
        self.assertTrue(all(r['rationale'] and 'source_conditions' in r for r in records))

    def test_wazer_documentary_menu_and_conditional_allocation_remain_distinct(self):
        graph=json.loads((FOLDER.parent/'research/panel-research/data/waterjet-wazer-v7.json').read_text())
        self.assertEqual(graph['initial_screen'], 'maintenance')
        self.assertEqual(len(graph['screens']), 17)
        self.assertEqual(len(graph['screens'][0]['labels']), 6)
        self.assertEqual(len(graph['transitions']), 14)
        self.assertFalse(any(t['from']=='pausing' and t['to']=='cancel-confirmation' for t in graph['transitions']))
        self.assertIn('unpinned', graph['identity']['version'])
        record=next(r for r in self.model['records'] if r['interface_id']==graph['id'])
        self.assertEqual(record['entity_status'], 'assumed_state')
        self.assertEqual(record['task_ids'], [])
        self.assertEqual(set(record['source_task_ids']),
                         {'source:waterjet-tank-clean','source:waterjet-abrasive-flow',
                          'source:waterjet-level-setup'})
        self.assertEqual(record['compatible_configuration_ids'],
                         ['waterjet-wazer-v7:v7-conditional-attention'])
        self.assertTrue(record['hold_reason'])  # Original documentary hold retains its reason.
        self.assertNotEqual(record.get('participation'), 'explicit_nonuse')
        source=graph['sources'][0]
        import hashlib
        manual=(FOLDER.parent/'research/panel-research'/source['local']).resolve()
        self.assertEqual(hashlib.sha256(manual.read_bytes()).hexdigest(), source['sha256'])
        reviews=json.loads((FOLDER/'taxonomy-review.json').read_text())
        decisions=[x for group in reviews for x in group['reviewed'] if x['interface_id']==graph['id']]
        self.assertEqual(len(decisions), len(graph['screens']))
        self.assertEqual(decisions[0]['current_type_id'], 'navigation')
        self.assertEqual(decisions[0]['verdict'], 'retain')

    def test_brother_tutorial_keeps_documentary_modes_and_allocations_separate(self):
        graph=json.loads((FOLDER.parent/'research/panel-research/data/embroidery-brother-pr1000e.json').read_text())
        self.assertEqual(graph['initial_screen'],'pattern-type')
        self.assertIsNone(graph['identity']['year'])
        states={r['id']:r for r in graph['screens']}
        self.assertEqual(len(states),12)
        self.assertEqual(len(graph['transitions']),16)
        self.assertTrue(all(t['from'] in states and t['to'] in states and t['evidence'] for t in graph['transitions']))
        self.assertNotIn('running',states)
        self.assertNotIn('ready',states)
        self.assertTrue(any(t['from']=='finished-message' and t['to']=='embroidery-settings' and t['action']=='OK' for t in graph['transitions']))
        self.assertIn('text-only',states['finished-message']['image']['note'].lower())
        self.assertIn('fragmented',states['pattern-category']['image']['note'])
        records=[r for r in self.model['records'] if r['interface_id']==graph['id']]
        self.assertEqual(len(records),12)
        documentary=[r for r in records if r['screen_id'].startswith('settings-key-page')]
        self.assertEqual(len(documentary),5)
        for row in documentary:
            self.assertEqual(row['entity_status'],'unresolved')
            self.assertIsNone(row['role'])
            self.assertIsNone(row['attention_role_weight'])
            self.assertEqual(row['task_ids'],[])
            self.assertEqual(row['source_task_ids'],[])
            self.assertEqual(row['compatible_configuration_ids'],[])
            self.assertTrue(row['hold_reason'])
            self.assertIsNone(states[row['screen_id']]['depth'])
            self.assertFalse(any(row['screen_id'] in (edge['from'],edge['to']) for edge in graph['transitions']))
        records=[r for r in records if r not in documentary]
        self.assertEqual(len(records),7)
        self.assertTrue(all(r['entity_status']=='assumed_state' and r['source_task_ids']
                            and r['compatible_configuration_ids']==
                            ['embroidery-brother-pr1000e:manual-xe9989-built-in-one-category']
                            for r in records))
        hold=next(c for c in self.model['configurations']
                  if c['configuration_id']=='embroidery-brother-pr1000e:documentary-hold')
        self.assertEqual(hold['eligible_state_ids'],[])
        reviews=[r for g in json.loads((FOLDER/'taxonomy-review.json').read_text()) for r in g['reviewed'] if r['interface_id']==graph['id']]
        self.assertEqual({r['screen_id'] for r in reviews if r['verdict']=='uncertain'},{'pattern-edit','embroidery-settings','settings-key-page4','settings-key-page5'})
        self.assertTrue(all(r['current_type_id']=='file-management' for r in reviews if r['screen_id'] in {'pattern-type','pattern-category','pattern-list'}))

    def test_wazer_expansion_distinguishes_figures_paths_and_unresolved_attention(self):
        graph=json.loads((FOLDER.parent/'research/panel-research/data/waterjet-wazer-v7.json').read_text())
        screens={s['id']:s for s in graph['screens']}
        self.assertEqual(len(screens),17)
        self.assertEqual(sum(s['image']['type']=='screenshot' for s in screens.values()),11)
        self.assertEqual(sum('Text-only' in s['image']['note'] for s in screens.values()),6)
        self.assertTrue({'file-select','set-nozzle-height','cutting','pausing','cancel-confirmation','total-cut-time'} <= screens.keys())
        self.assertFalse({'move-origin','dry-run','restart-cut','check-cut-extents'} & screens.keys())
        self.assertTrue(all(t['from'] in screens and t['to'] in screens and t['evidence'] for t in graph['transitions']))
        conditional=[r for r in self.model['records'] if r['interface_id']==graph['id']]
        self.assertEqual(len(conditional),17)
        self.assertTrue(all(r['entity_status']=='assumed_state'
                            and r['compatible_configuration_ids']==['waterjet-wazer-v7:v7-conditional-attention']
                            for r in conditional))
        hold=next(c for c in self.model['configurations']
                  if c['configuration_id']=='waterjet-wazer-v7:documentary-hold')
        self.assertEqual(hold['eligible_state_ids'],[])
        world=next(c for c in self.model['configurations']
                   if c['configuration_id']=='waterjet-wazer-v7:v7-conditional-attention')
        self.assertEqual(len(world['eligible_state_ids']),17)
        self.assertIn('door_open_before_start',world['world_conditions'])

    def test_every_active_state_has_task_role_and_compatible_world(self):
        for r in self.model['records']:
            if r['entity_status'] not in {'assumed_state','alias'}: continue
            self.assertTrue(r['task_ids'] or r.get('source_task_ids') or
                            (r.get('participation')=='explicit_nonuse' and r.get('explicit_nonuse_reason')),r['state_id'])
            self.assertIn(r['role'],{'glance','read','edit'})
            self.assertTrue(any(r['state_id'] in c['eligible_state_ids'] for c in self.model['configurations']),r['state_id'])

    def test_unidentified_functions_are_held_not_zero_use(self):
        held_ids = {'cnc-fanuc-20ta-crt-mdi-1994:custom',
                    'plotter-hp-designjet-650c-lcd-quickref-1993:menu-demo-plots'}
        held = [r for r in self.model['records'] if r['state_id'] in held_ids]
        self.assertEqual(len(held), 2)
        for record in held:
            self.assertEqual(record['entity_status'], 'unresolved')
            self.assertEqual(record['task_ids'], [])
            self.assertTrue(record['hold_reason'])
            self.assertNotEqual(record.get('participation'), 'explicit_nonuse')
            self.assertFalse(any(record['state_id'] in c['eligible_state_ids']
                                 for c in self.model['configurations']))

    def test_prusa_ruida_task_review_keeps_unmatched_associations_unknown(self):
        import json
        review = json.loads((FOLDER/'prusa-ruida-functional-review.json').read_text())
        held_ids = set(review['task_participation_integration']['held_state_ids'])
        self.assertEqual(len(held_ids), 13)
        indexed = {r['state_id']: r for r in self.model['records']}
        resolved = {**review['new_task_association_followup']['links'],
                    **review['literal_parameter_task_followup']['links']}
        self.assertEqual(len(resolved), 7)
        self.assertTrue(set(resolved).issubset(held_ids))
        for state_id, task_id in resolved.items():
            row = indexed[state_id]
            self.assertEqual(row['entity_status'], 'assumed_state')
            self.assertEqual(row['task_ids'], [task_id])
            self.assertEqual(row['role'], 'edit')
            self.assertEqual(row['attention_role_weight'], 4)
            self.assertTrue(any(state_id in c['eligible_state_ids'] for c in self.model['configurations']))
        held_ids -= set(resolved)
        self.assertEqual(len(held_ids), 6)
        for state_id in held_ids:
            self.assertEqual(indexed[state_id]['entity_status'], 'unresolved')
            self.assertEqual(indexed[state_id]['task_ids'], [])
            self.assertTrue(indexed[state_id]['hold_reason'])
            self.assertFalse(any(state_id in c['eligible_state_ids'] for c in self.model['configurations']))
        hub = indexed['fdm-prusa-mk4-lcd:home.control.calibrations-tests']
        self.assertEqual(hub['task_ids'], ['sensors'])
        self.assertNotIn('home', hub['task_ids'])

    def test_transient_startup_states_have_no_recurring_monitor_demand(self):
        import json,re
        pattern=re.compile(r'start.?up|splash|logo|\bboot|power.?on|self.?test|self.?check',re.I)
        catalogue=json.loads((FOLDER/'catalog.json').read_text())['screens']
        named={(s['interface_id'],s['screen_id']) for s in catalogue if pattern.search(s['title']+' '+s['screen_id'])}
        self.assertEqual(len(named),24)
        reviewed=[r for r in self.model['records'] if (r['interface_id'],r['screen_id']) in named]
        self.assertTrue(all(r.get('startup_semantic_review') for r in reviewed))
        passive=[r for r in reviewed if r.get('participation')=='explicit_nonuse']
        self.assertEqual(len(passive),3)
        self.assertTrue(all(not r['task_ids'] and 'not a claim never seen' in r['explicit_nonuse_reason'] for r in passive))
        for r in reviewed:
            if r['screen_id'] in {'power_on','startup','power-on-self-test'} and r.get('participation')=='explicit_nonuse':
                self.assertNotIn('monitor-progress',r['task_ids'])
                self.assertNotIn('monitor-process',r['task_ids'])

    def test_configuration_machine_ids_match_owner_vocabulary(self):
        import json
        normalized=set(json.loads((FOLDER/'supplemental-model.json').read_text())['normalized_machine_ids'])
        authored=json.loads((FOLDER/'hypothetical-configurations.json').read_text())['configurations']
        self.assertEqual({c['configuration_id'] for c in self.model['configurations']},
                         {c['configuration_id'] for c in authored} |
                         {'waterjet-wazer-v7:v7-conditional-attention',
                          'embroidery-brother-pr1000e:manual-xe9989-built-in-one-category'})
        self.assertTrue(all(c['machine_id'] in normalized for c in self.model['configurations']))
        worlds={c['interface_id']:c for c in self.model['configurations']}
        self.assertEqual(worlds['cnc-ddcsv1-1-offline-controller-2015']['machine_id'],'cnc-router')
        self.assertEqual(worlds['plotter-hp-designjet-650c-lcd-quickref-1993']['machine_id'],'inkjet-plotter')

    def test_snapmaker_modules_are_mutually_exclusive(self):
        worlds=[c for c in self.model['configurations'] if 'snapmaker' in c['interface_id']]
        self.assertEqual({c['machine_id'] for c in worlds},{'fdm','laser'})
        for c in worlds:
            names=' '.join(c['eligible_state_ids'])
            if c['machine_id']=='laser': self.assertNotIn('3dp-files-local', names)
            else:
                for laser_only in ['laser-goggles','autofocus-thickness','set-origin','select-mode',':preview']:
                    self.assertNotIn(laser_only,names)

    def test_alias_cycles_and_unknown_tasks_rejected(self):
        import copy
        m=copy.deepcopy(self.model)
        m['records'][0]['task_ids']=['not-a-canonical-task']
        with self.assertRaises(ValueError): validate_registry(FOLDER,m)
        m=copy.deepcopy(self.model)
        m['records'][0].update(entity_status='alias',state_id='missing:state')
        with self.assertRaises(ValueError): validate_registry(FOLDER,m)

    def test_caller_surface_does_not_get_independent_budget(self):
        callers=[r for r in self.model['records'] if r['relationship']=='caller-dependent surface']
        self.assertTrue(callers)
        for record in callers:
            self.assertTrue(record['caller_state_ids'])
            if record['entity_status']=='unresolved':
                self.assertFalse(record['task_ids'])
                self.assertTrue(record['hold_reason'])
                self.assertIn('no numerical task allocation',record['participation_basis'])
            else:
                self.assertEqual(record['participation_basis'],
                                 'caller task participation; no independent budget')

    def test_aliases_share_demand_and_components_precede_view_weights(self):
        records=self.model['records']
        canonical={r['state_id'] for r in records if r['entity_status']!='alias'}
        aliases=[r for r in records if r['entity_status']=='alias']
        self.assertEqual(len(aliases),13)
        self.assertTrue(all(r['state_id'] in canonical for r in aliases))
        for record in records:
            if record['role'] is None:
                self.assertEqual(record['entity_status'], 'unresolved')
                self.assertNotIn('allocation_scope', record)
            else:
                self.assertEqual(record['allocation_scope'],
                                 'task component before views; no screenshot-count multiplier')

    def test_incompatible_and_physical_participation_rejected(self):
        import copy
        m=copy.deepcopy(self.model)
        physical=next(r for r in m['records'] if r['entity_status']=='physical_reference')
        cfg=next(c for c in m['configurations'] if c['interface_id']==physical['interface_id'])
        cfg['eligible_state_ids'].append(physical['state_id'])
        with self.assertRaises(ValueError): validate_registry(FOLDER,m)
        m=copy.deepcopy(self.model)
        state=next(r for r in m['records'] if r['screen_id']=='3dp-files-local' and 'snapmaker' in r['interface_id'])
        cfg=next(c for c in m['configurations'] if c['interface_id']==state['interface_id'] and c['machine_id']=='laser')
        cfg['eligible_state_ids'].append(state['state_id'])
        with self.assertRaises(ValueError): validate_registry(FOLDER,m)

    def test_image_reuse_alone_does_not_alias_distinct_processes(self):
        selected={r['screen_id']:r for r in self.model['records'] if r['interface_id']=='fdm-marlin-btt-tft35-touch'}
        self.assertNotEqual(selected['pid_busy']['state_id'],selected['mpc_busy']['state_id'])

if __name__=='__main__': unittest.main()
