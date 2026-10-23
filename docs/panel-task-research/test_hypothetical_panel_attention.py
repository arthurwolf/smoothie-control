"""Integrated conditional-world regressions; numbers remain analyst assumptions."""
import copy
import hashlib
import json
from pathlib import Path
import unittest
from unittest.mock import patch

from hypothetical_model import CASES, _frequency, generate_hypothetical_model
from hypothetical_owners import resolve_hypothetical_owners
from hypothetical_panel_attention import (WAZER_ID, BROTHER_WORLD_ID, _index_spec,
    apply_conditional_overlay, compile_conditional_context, load_attention_spec,
    load_brother_provider, validate_conditional_registry)
from hypothetical_waterjet import compile_waterjet_source

FOLDER=Path(__file__).parent
W_CFG='waterjet-wazer-v7:v7-conditional-attention'
B_CFG='embroidery-brother-pr1000e:manual-xe9989-built-in-one-category'
SOURCE_PHASES={
    'waterjet-wazer-v7:maintenance':('day-to-day',),
    'waterjet-wazer-v7:output-check':('setup','day-to-day'),
    'waterjet-wazer-v7:total-cut-time':('setup','day-to-day','debugging'),
}

def legacy_spec_loader(authored_spec):
    """Independent opt-out fixtures must not follow publication selection."""
    baseline=copy.deepcopy(authored_spec)
    baseline['brother_phase_extension']['enabled']=False
    return lambda *args, **kwargs: copy.deepcopy(baseline)


class ConditionalAttentionTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.before={name:hashlib.sha256((FOLDER/name).read_bytes()).hexdigest()
                    for name in ('hypothetical-state-assumptions.json',
                                 'hypothetical-configurations.json',
                                 'hypothetical-waterjet.json','usage-model.json',
                                 'hypothetical-panel-attention.json')}
        cls.published_spec=load_attention_spec(FOLDER)
        loader=legacy_spec_loader(cls.published_spec)
        cls.spec=loader(FOLDER)
        # Both the model's imported alias and overlay loader must see opt-out.
        # Each call gets an independent value; the disk spec is never altered.
        with patch('hypothetical_model.load_attention_spec',side_effect=loader), \
             patch('hypothetical_panel_attention.load_attention_spec',side_effect=loader):
            cls.result=generate_hypothetical_model(FOLDER)
        cls.owners=resolve_hypothetical_owners(FOLDER)
        cls.brother=load_brother_provider(FOLDER,CASES)
        cls.after={name:hashlib.sha256((FOLDER/name).read_bytes()).hexdigest()
                   for name in cls.before}

    def scope(self,cfg,phase='day-to-day',profile='occasional'):
        return next(s for s in self.result['scopes']
                    if s['scope']['configuration_id']==cfg
                    and s['scope']['phase']==phase
                    and s['scope']['user_profile_id']==profile)

    def row(self,cfg,name,phase='day-to-day',profile='occasional'):
        scope=self.scope(cfg,phase,profile)
        return next(r for r in scope['results'] if r['screen_id']==name)

    def audit(self,cfg,phase,case='reference',profile='occasional'):
        return next(a for a in self.result['accounting_audit']
                    if a['configuration_id']==cfg and a['profile_id']==profile
                    and a['phase']==phase and a['case_id']==case)

    def wazer_context(self,phase,spec,profile='occasional'):
        cfg=next(c for c in self.result['configurations'] if c['configuration_id']==W_CFG)
        records=[r for r in self.result['records'] if r['interface_id']==cfg['interface_id']]
        return compile_conditional_context(cfg,profile,phase,records,self.owners,
            self.result['source_model'],self.brother,spec,CASES)[0]

    def test_brother_phase_extension_is_opt_in_and_preserves_partial_running_attention(self):
        extension=self.spec.get('brother_phase_extension')
        self.assertIsNotNone(extension, 'Reviewed Brother extension is missing')
        self.assertFalse(extension['enabled'])
        spec=copy.deepcopy(self.spec)
        spec['brother_phase_extension']['enabled']=True
        _index_spec(spec)
        cfg=next(c for c in self.result['configurations'] if c['configuration_id']==B_CFG)
        records=[r for r in self.result['records'] if r['interface_id']==cfg['interface_id']]
        context,audits=compile_conditional_context(cfg,'occasional','setup',records,self.owners,
            self.result['source_model'],self.brother,spec,CASES)
        reference=next(c for c in context['cases'] if c['case_id']=='reference')['demand']
        self.assertAlmostEqual(reference['embroidery-brother-pr1000e/embroidering']['attention_minutes'],1.89)
        self.assertEqual(reference['embroidery-brother-pr1000e/pattern-type'],
                         {'state_use_episodes':0,'attention_minutes':0})
        running=next(r for r in context['compiled'] if r['record_key'].endswith('/embroidering'))
        self.assertFalse(running['owner_coverage_complete'])

    def test_legacy_fixture_stays_off_when_authored_extension_is_enabled(self):
        authored=copy.deepcopy(self.published_spec)
        authored['brother_phase_extension']['enabled']=True
        loader=legacy_spec_loader(authored)
        import hypothetical_model
        import hypothetical_panel_attention
        original_alias=hypothetical_model.load_attention_spec
        original_overlay=hypothetical_panel_attention.load_attention_spec
        with patch('hypothetical_model.load_attention_spec',side_effect=loader), \
             patch('hypothetical_panel_attention.load_attention_spec',side_effect=loader):
            first=hypothetical_model.load_attention_spec(FOLDER)
            second=hypothetical_panel_attention.load_attention_spec(FOLDER)
            self.assertIs(first['brother_phase_extension']['enabled'],False)
            self.assertIs(second['brother_phase_extension']['enabled'],False)
            first['brother_phase_extension']['enabled']=True
            self.assertIs(second['brother_phase_extension']['enabled'],False)
            self.assertIs(hypothetical_model.load_attention_spec(FOLDER)['brother_phase_extension']['enabled'],False)
        self.assertIs(hypothetical_model.load_attention_spec,original_alias)
        self.assertIs(hypothetical_panel_attention.load_attention_spec,original_overlay)
        self.assertIs(authored['brother_phase_extension']['enabled'],True)
        self.assertIs(self.spec['brother_phase_extension']['enabled'],False)
        self.assertEqual(self.before['hypothetical-panel-attention.json'],
            hashlib.sha256((FOLDER/'hypothetical-panel-attention.json').read_bytes()).hexdigest())

    def test_authored_phase_nonparticipation_is_explicit_zero_without_owner_allocation(self):
        spec=copy.deepcopy(self.spec)
        spec['phase_nonparticipation']=[dict(state_id='waterjet-wazer-v7:close-door',
            phase='maintenance',basis='analyst_assumption',
            reason='Selected maintenance workload has no start event.')]
        _index_spec(spec)
        baseline=self.wazer_context('maintenance',{**spec,'phase_nonparticipation':[]})
        self.assertEqual(next(r for r in baseline['compiled']
            if r['record_key']=='waterjet-wazer-v7/close-door')['disposition'],'unresolved')
        changed=self.wazer_context('maintenance',spec)
        target=next(r for r in changed['compiled']
            if r['record_key']=='waterjet-wazer-v7/close-door')
        self.assertEqual(target['disposition'],'modelled')
        self.assertEqual(target['explicit_nonuse_reason'],spec['phase_nonparticipation'][0]['reason'])
        for case in changed['cases']:
            self.assertEqual(case['demand'][target['record_key']],
                             {'state_use_episodes':0,'attention_minutes':0})
        self.assertEqual(changed['cases'][0]['demand'].keys()-baseline['cases'][0]['demand'].keys(),
                         {target['record_key']})

    def test_phase_nonparticipation_rejects_positive_owner_even_without_binding(self):
        spec=copy.deepcopy(self.spec)
        spec['phase_nonparticipation']=[dict(state_id='waterjet-wazer-v7:lift-nozzle',
            phase='debugging',basis='analyst_assumption',reason='Hypothetical absence.')]
        _index_spec(spec)
        with self.assertRaisesRegex(ValueError,'positive'):
            self.wazer_context('debugging',spec)

    def test_phase_nonparticipation_rejects_invalid_rules(self):
        valid=dict(state_id='waterjet-wazer-v7:close-door',phase='maintenance',
                   basis='analyst_assumption',reason='No start event in this selected phase.')
        invalid=[
            [valid,valid],
            [{**valid,'state_id':'waterjet-wazer-v7:does-not-exist'}],
            [{**valid,'state_id':'embroidery-brother-pr1000e:pattern-type'}],
            [{**valid,'state_id':'waterjet-wazer-v7:maintenance'}],
            [{**valid,'phase':'day-to-day'}],
            [{**valid,'phase':'steady-state'}],
            [{**valid,'basis':'observed'}],
            [{**valid,'reason':'  '}],
        ]
        for rules in invalid:
            with self.subTest(rules=rules):
                with self.assertRaises(ValueError):
                    _index_spec({**self.spec,'phase_nonparticipation':rules})

    def test_phase_rules_preserve_owner_budgets_and_existing_raw_contributions(self):
        cfg=next(c for c in self.result['configurations'] if c['configuration_id']==W_CFG)
        records=[r for r in self.result['records'] if r['interface_id']==cfg['interface_id']]
        no_rules={**self.spec,'phase_nonparticipation':[]}
        for profile in ('occasional','prototype','repeat-production'):
            for phase in ('setup','day-to-day','debugging','maintenance'):
                baseline,old_audits=compile_conditional_context(cfg,profile,phase,records,
                    self.owners,self.result['source_model'],self.brother,no_rules,CASES)
                changed,new_audits=compile_conditional_context(cfg,profile,phase,records,
                    self.owners,self.result['source_model'],self.brother,self.spec,CASES)
                self.assertEqual(old_audits,new_audits)
                for old_case,new_case in zip(baseline['cases'],changed['cases'],strict=True):
                    self.assertEqual(old_case['case_id'],new_case['case_id'])
                    for key,demand in old_case['demand'].items():
                        self.assertEqual(new_case['demand'][key],demand)
                    for key in new_case['demand'].keys()-old_case['demand'].keys():
                        self.assertEqual(new_case['demand'][key],
                                         {'state_use_episodes':0,'attention_minutes':0})

    def test_source_phase_rules_are_opt_in_and_zero_in_every_profile_and_case(self):
        spec=copy.deepcopy(self.spec)
        rules=[dict(state_id=sid,phase=phase,basis='analyst_assumption',
                    reason='Analyst assumes declared source owners exhaust this selected workload purpose.')
               for sid,phases in SOURCE_PHASES.items() for phase in phases]
        spec['source_phase_nonparticipation']=rules
        _index_spec(spec)
        no_rules={key:value for key,value in spec.items() if key!='source_phase_nonparticipation'}
        for profile in ('occasional','prototype','repeat-production'):
            for sid,phases in SOURCE_PHASES.items():
                for phase in phases:
                    baseline=self.wazer_context(phase,no_rules,profile)
                    changed=self.wazer_context(phase,spec,profile)
                    key=sid.replace(':','/')
                    self.assertEqual(next(r for r in baseline['compiled']
                        if r['record_key']==key)['disposition'],'unresolved')
                    declared=next(r for r in changed['compiled'] if r['record_key']==key)
                    self.assertEqual(declared['disposition'],'modelled')
                    self.assertEqual(declared['explicit_nonuse_reason'],next(r['reason'] for r in rules
                        if r['state_id']==sid and r['phase']==phase))
                    for case in changed['cases']:
                        self.assertNotIn(key,next(c for c in baseline['cases']
                            if c['case_id']==case['case_id'])['demand'])
                        self.assertEqual(case['demand'][key],
                                         {'state_use_episodes':0,'attention_minutes':0})

    def test_source_phase_rules_reject_invalid_inventory_and_positive_owner(self):
        valid=dict(state_id='waterjet-wazer-v7:maintenance',phase='day-to-day',
                   basis='analyst_assumption',reason='Finite selected maintenance-menu purpose.')
        invalid=[
            [valid,valid],
            [{**valid,'state_id':'waterjet-wazer-v7:unknown'}],
            [{**valid,'state_id':'waterjet-wazer-v7:close-door'}],
            [{**valid,'state_id':'embroidery-brother-pr1000e:pattern-type'}],
            [{**valid,'phase':'maintenance'}],
            [{**valid,'phase':'steady-state'}],
            [{**valid,'basis':'observed'}],
            [{**valid,'reason':'  '}],
        ]
        for rules in invalid:
            with self.subTest(rules=rules):
                with self.assertRaises(ValueError):
                    _index_spec({**self.spec,'source_phase_nonparticipation':rules})
        # Bypass static validation to exercise the selected-case owner guard itself.
        bound={**self.spec,'source_phase_nonparticipation':[{**valid,'phase':'setup'}]}
        with self.assertRaisesRegex(ValueError,'positive'):
            self.wazer_context('setup',bound)

    def test_source_phase_rules_preserve_receipts_and_positive_contributions(self):
        cfg=next(c for c in self.result['configurations'] if c['configuration_id']==W_CFG)
        records=[r for r in self.result['records'] if r['interface_id']==cfg['interface_id']]
        no_rules={key:value for key,value in self.spec.items()
                  if key!='source_phase_nonparticipation'}
        for profile in ('occasional','prototype','repeat-production'):
            for phase in ('setup','day-to-day','debugging','maintenance'):
                baseline,old_audits=compile_conditional_context(cfg,profile,phase,records,
                    self.owners,self.result['source_model'],self.brother,no_rules,CASES)
                changed,new_audits=compile_conditional_context(cfg,profile,phase,records,
                    self.owners,self.result['source_model'],self.brother,self.spec,CASES)
                self.assertEqual(new_audits,old_audits)
                for old_case,new_case in zip(baseline['cases'],changed['cases'],strict=True):
                    self.assertEqual(old_case['case_id'],new_case['case_id'])
                    for key,demand in old_case['demand'].items():
                        self.assertEqual(new_case['demand'][key],demand)
                    for key in new_case['demand'].keys()-old_case['demand'].keys():
                        self.assertEqual(new_case['demand'][key],
                                         {'state_use_episodes':0,'attention_minutes':0})

    def test_authored_source_phase_inventory_exports_six_explained_zero_cells(self):
        rules=self.spec['source_phase_nonparticipation']
        expected={(sid,phase) for sid,phases in SOURCE_PHASES.items() for phase in phases}
        self.assertEqual({(r['state_id'],r['phase']) for r in rules},expected)
        self.assertEqual(len(rules),6)
        states={s['state_id']:s for s in self.spec['states']}
        for rule in rules:
            self.assertEqual(states[rule['state_id']]['task_ids'],[])
            screen=rule['state_id'].split(':',1)[1]
            for profile in ('occasional','prototype','repeat-production'):
                row=self.row(W_CFG,screen,rule['phase'],profile)
                self.assertEqual(row['status'],'explicit_zero')
                self.assertEqual(row['state_use_episodes'],0)
                self.assertEqual(row['attention_minutes'],0)
                self.assertEqual(row['explicit_nonuse_reason'],rule['reason'])

    def test_exact_24_targets_and_original_configs_preserved(self):
        original=json.loads((FOLDER/'hypothetical-configurations.json').read_text())['configurations']
        output={c['configuration_id']:c for c in self.result['configurations']}
        self.assertEqual(len(self.spec['states']),24)
        self.assertEqual(len(self.spec['bindings']),22)
        for cfg in original:self.assertEqual(output[cfg['configuration_id']],cfg)
        self.assertEqual(output['waterjet-wazer-v7:documentary-hold']['eligible_state_ids'],[])
        self.assertEqual(output['embroidery-brother-pr1000e:documentary-hold']['eligible_state_ids'],[])
        self.assertEqual(len(self.result['configurations']),len(original)+2)

    def test_all_24_have_positive_authored_context(self):
        targets={s['state_id'] for s in self.spec['states']}
        positive={r['state_id'] for scope in self.result['scopes']
                  if scope['scope'].get('conditional_world_id')
                  for r in scope['results'] if r['status']=='estimated'
                  and r['state_use_episodes']>0 and r['attention_minutes']>0}
        self.assertEqual(positive,targets)

    def test_unruled_brother_phase_stays_unknown_and_authored_wazer_zero_is_explicit(self):
        self.assertEqual(self.row(B_CFG,'pattern-type','debugging')['status'],'unresolved')
        self.assertIsNone(self.row(B_CFG,'pattern-type','debugging')['score'])
        self.assertEqual(self.row(B_CFG,'pattern-type','steady-state')['status'],'unresolved')
        self.assertIsNone(self.row(B_CFG,'pattern-type','steady-state')['attention_minutes'])
        close_door=self.row(W_CFG,'close-door','maintenance')
        self.assertEqual(close_door['status'],'explicit_zero')
        self.assertEqual(close_door['state_use_episodes'],0)
        self.assertEqual(close_door['attention_minutes'],0)
        self.assertEqual(close_door['explicit_nonuse_reason'],next(r['reason'] for r in
            self.spec['phase_nonparticipation'] if r['state_id']=='waterjet-wazer-v7:close-door'
            and r['phase']=='maintenance'))

    def test_world_and_horizon_separate_comparators(self):
        brother=self.scope(B_CFG)
        hold=self.scope('embroidery-brother-pr1000e:documentary-hold')
        self.assertNotEqual(brother['scope']['comparator_id'],hold['scope']['comparator_id'])
        self.assertEqual(brother['scope']['conditional_world_id'],BROTHER_WORLD_ID)
        self.assertEqual(self.scope(B_CFG,'setup')['scope']['horizon_unit'],'commissioning_episode')
        self.assertEqual(self.scope(B_CFG,'steady-state')['scope']['horizon_length'],30)

    def test_brother_independent_reference_oracle(self):
        expected={
            'pattern-type':(9,.81585,20.5355),
            'pattern-category':(9,1.0198125,20.9429),
            'pattern-list':(9,2.039625,22.5074),
            'pattern-edit':(12.375,11.366775,30.1836),
            'embroidery-settings':(12.375,17.64,31.7540),
            'embroidering':(40.5,58.708125,45.1854),
            'finished-message':(9,7.56,26.4702),
        }
        for name,(uses,minutes,score) in expected.items():
            row=self.row(B_CFG,name)
            self.assertAlmostEqual(row['state_use_episodes'],uses,places=7)
            self.assertAlmostEqual(row['attention_minutes'],minutes,places=7)
            self.assertAlmostEqual(row['score'],score,places=3)

    def test_joint_optional_editing_conserves_unallocated_ui(self):
        expected={'optional-off':(80.5455,98.413875),
                  'reference':(99.1501875,79.8091875),
                  'optional-on':(117.754875,61.2045)}
        for case,(allocated,unresolved) in expected.items():
            audit=self.audit(B_CFG,'day-to-day',case)
            self.assertAlmostEqual(audit['allocated_attention_minutes'],allocated,places=6)
            self.assertAlmostEqual(audit['unresolved_attention_minutes'],unresolved,places=6)
            self.assertAlmostEqual(audit['ui_budget_minutes'],178.959375,places=6)
        self.assertGreater(self.row(B_CFG,'pattern-edit')['state_use_episodes'],9)

    def test_wazer_local_roots_have_distinct_receipts(self):
        expected={('debugging','source:wazer-output-check'):(.05175,.0388125,.0129375),
                  ('maintenance','source:wazer-output-check'):(.0140625,.010546875,.003515625),
                  ('maintenance','source:wazer-runtime-review'):(.0703125,.052734375,.017578125)}
        for (phase,owner),(ui,allocated,unresolved) in expected.items():
            receipt=next(r for r in self.audit(W_CFG,phase)['owner_receipts']
                         if r['owner_id']==owner)
            self.assertAlmostEqual(receipt['ui_budget_minutes'],ui,places=9)
            self.assertAlmostEqual(receipt['allocated_attention_minutes'],allocated,places=9)
            self.assertAlmostEqual(receipt['unresolved_attention_minutes'],unresolved,places=9)

    def test_physical_source_parts_have_zero_panel_attention(self):
        rows=[part for audit in self.result['accounting_audit']
              if audit['configuration_id']==W_CFG and audit['case_id']=='reference'
              for receipt in audit['owner_receipts'] for part in receipt['parts']
              if part['part_id'] in {'waterjet-abrasive-path','waterjet-cutbed-level','waterjet-water-seals'}]
        self.assertTrue(rows)
        self.assertTrue(all(part['ui_budget_minutes']==0
                            and part['allocated_attention_minutes']==0 for part in rows))
        self.assertTrue(any(part['active_budget_minutes']>0 for part in rows))

    def test_original_screenless_wazer_object_is_unchanged(self):
        owners=resolve_hypothetical_owners(FOLDER)
        spec=json.loads((FOLDER/'hypothetical-waterjet.json').read_text())
        source=compile_waterjet_source(owners,spec,CASES,_frequency)
        self.assertEqual(self.result['source_model'],source)
        self.assertIsNone(source['scenarios'][0]['screen_results'])
        self.assertIsNone(source['scenarios'][0]['observed_frequency'])

    def test_selected_alternative_timeline_counts_and_scalar_metrics(self):
        timelines=[t for t in self.result['timelines'] if t.get('conditional_world_id')]
        self.assertEqual(len(timelines),24)
        for timeline in timelines:
            self.assertTrue(timeline['source_model_id'])
            self.assertEqual(timeline['horizon_unit'],
                             'commissioning_episode' if timeline['phase']=='setup' else 'day')
            for action in timeline['actions']:
                self.assertEqual(set(action['reference_metrics']),{'occurrences','active_minutes','ui_minutes'})
                self.assertLessEqual(action['reference_metrics']['ui_minutes'],
                                     action['reference_metrics']['active_minutes']+1e-9)
                self.assertEqual(action['source_model_id'],timeline['source_model_id'])
        brother=[t for t in timelines if t['conditional_world_id']==BROTHER_WORLD_ID]
        self.assertEqual(sum(len(t['actions']) for t in brother),69)

    def test_reference_metrics_are_not_marginal_envelope_product(self):
        timeline=next(t for t in self.result['timelines'] if t.get('conditional_world_id')==BROTHER_WORLD_ID
                      and t['phase']=='day-to-day' and t['profile_id']=='occasional')
        select=next(a for a in timeline['actions'] if a['task_id']=='embroidery.select')
        metrics=select['reference_metrics']
        self.assertEqual(metrics['occurrences'],9)
        self.assertAlmostEqual(metrics['ui_minutes'],20.39625)
        marginal_product=select['frequency'][1]*select['active_minutes'][1]*select['panel_fraction'][1]
        self.assertAlmostEqual(marginal_product,metrics['ui_minutes'])
        low_marginal_product=select['frequency'][0]*select['active_minutes'][0]*select['panel_fraction'][0]
        self.assertNotEqual(low_marginal_product,metrics['ui_minutes'])
        self.assertIn('never multiply',select['range_semantics'])

    def test_wazer_marginal_timeline_ranges_are_not_projection_inputs(self):
        cfg=next(c for c in self.result['configurations'] if c['configuration_id']==W_CFG)
        records=[r for r in self.result['records'] if r['interface_id']==cfg['interface_id']]
        baseline,_=compile_conditional_context(cfg,'occasional','maintenance',records,
            self.owners,self.result['source_model'],self.brother,self.spec,CASES)
        poisoned=copy.deepcopy(self.result['source_model'])
        for scenario in poisoned['scenarios']:
            for timeline in scenario['timelines']:
                for action in timeline['actions']:
                    action['frequency']=[999,999,999]
                    action['active_minutes']=[999,999,999]
                    action['panel_fraction']=[1,1,1]
        changed,_=compile_conditional_context(cfg,'occasional','maintenance',records,
            self.owners,poisoned,self.brother,self.spec,CASES)
        self.assertEqual(changed['cases'],baseline['cases'])

    def test_unselected_workload_inputs_cannot_enter_other_world(self):
        brother_cfg=next(c for c in self.result['configurations'] if c['configuration_id']==B_CFG)
        brother_rows=[r for r in self.result['records'] if r['interface_id']==brother_cfg['interface_id']]
        baseline,_=compile_conditional_context(brother_cfg,'occasional','day-to-day',
            brother_rows,self.owners,self.result['source_model'],self.brother,self.spec,CASES)
        changed,_=compile_conditional_context(brother_cfg,'occasional','day-to-day',
            brother_rows,self.owners,{'scenarios':[]},self.brother,self.spec,CASES)
        self.assertEqual(changed['cases'],baseline['cases'])
        wazer_cfg=next(c for c in self.result['configurations'] if c['configuration_id']==W_CFG)
        wazer_rows=[r for r in self.result['records'] if r['interface_id']==wazer_cfg['interface_id']]
        baseline,_=compile_conditional_context(wazer_cfg,'occasional','maintenance',
            wazer_rows,self.owners,self.result['source_model'],self.brother,self.spec,CASES)
        changed,_=compile_conditional_context(wazer_cfg,'occasional','maintenance',
            wazer_rows,self.owners,self.result['source_model'],{},self.spec,CASES)
        self.assertEqual(changed['cases'],baseline['cases'])

    def test_alias_and_partial_route_sources_are_not_mutated(self):
        self.assertEqual(self.before,self.after)
        expected={
            'waterjet-wazer-file-selection-allocation-model.json':'11e26da76d1dacb69d4fa8c7e22b55dc6ef35b70979d318044c2bf6f3e1825f8',
            'embroidery-brother-pattern-selection-allocation-model.json':'bbf401043f1586aa79c2c1dad342bbf09a8b85839fcb421d65cc2b5b3fdf0301',
        }
        for name,digest in expected.items():
            self.assertEqual(hashlib.sha256((FOLDER/name).read_bytes()).hexdigest(),digest)

    def test_original_documentary_scope_remains_unresolved(self):
        for cfg in ('waterjet-wazer-v7:documentary-hold','embroidery-brother-pr1000e:documentary-hold'):
            for phase in ('setup','day-to-day','debugging','maintenance','steady-state'):
                scope=self.scope(cfg,phase)
                self.assertTrue(all(r['status']=='unresolved' for r in scope['results']))
                self.assertTrue(all(r['score'] is None for r in scope['results']))

    def test_changed_target_preimage_is_rejected(self):
        base=dict(records=json.loads((FOLDER/'hypothetical-state-assumptions.json').read_text())['records'],
                  configurations=json.loads((FOLDER/'hypothetical-configurations.json').read_text())['configurations'])
        altered=copy.deepcopy(base)
        next(r for r in altered['records'] if r['state_id']=='waterjet-wazer-v7:close-door')['source_conditions']='changed'
        with self.assertRaises(ValueError):apply_conditional_overlay(FOLDER,altered)

    def test_forged_source_task_and_wrong_world_fail(self):
        model=dict(records=copy.deepcopy(self.result['records']),
                   configurations=copy.deepcopy(self.result['configurations']))
        next(r for r in model['records'] if r['state_id']=='embroidery-brother-pr1000e:pattern-type')['source_task_ids']=['composite:fake']
        with self.assertRaises(ValueError):validate_conditional_registry(FOLDER,model,self.spec)
        changed=copy.deepcopy(self.spec)
        next(w for w in changed['worlds'] if w['conditional_world_id']==WAZER_ID)['world_conditions'].remove('door_open_before_start')
        with self.assertRaises(ValueError):_index_spec(changed)

    def test_rejects_duplicate_state_inventory_even_when_total_stays_24(self):
        changed=copy.deepcopy(self.spec)
        changed['states'][-1]=copy.deepcopy(changed['states'][0])
        with self.assertRaises(ValueError):_index_spec(changed)

    def test_rejects_duplicate_canonical_records_before_overlay(self):
        model={
            'records':json.loads((FOLDER/'hypothetical-state-assumptions.json').read_text())['records'],
            'configurations':json.loads((FOLDER/'hypothetical-configurations.json').read_text())['configurations'],
        }
        model['records'].append(copy.deepcopy(model['records'][0]))
        with self.assertRaises(ValueError):apply_conditional_overlay(FOLDER,model)

    def test_conditional_export_readback_rejects_mixed_world_and_stale_receipts(self):
        from verify_hypothetical import verify_conditional_worlds, verify_source_model
        self.assertEqual(verify_conditional_worlds(self.result),24)
        self.assertEqual(verify_source_model(self.result,FOLDER),12)
        changed=copy.deepcopy(self.result)
        timeline=next(t for t in changed['timelines'] if t.get('conditional_world_id'))
        timeline['actions'][0]['reference_metrics']['ui_minutes']+=1
        with self.assertRaises(AssertionError):verify_conditional_worlds(changed)
        changed=copy.deepcopy(self.result)
        timeline=next(t for t in changed['timelines'] if t.get('conditional_world_id'))
        timeline['conditional_world_id']='different-world'
        with self.assertRaises(AssertionError):verify_conditional_worlds(changed)

    def test_conditional_audits_export_the_existing_owner_attention_contract(self):
        for audit in self.result['accounting_audit']:
            if not audit.get('conditional_world_id'):continue
            self.assertEqual(audit['attention_minutes_by_owner'],
                {r['owner_id']:r['allocated_attention_minutes'] for r in audit['owner_receipts']})

    def test_no_empirical_or_complete_source_score_claim(self):
        self.assertFalse(self.result['summary']['measured_behavior'])
        for scope in self.result['scopes']:
            if not scope['scope'].get('conditional_world_id'):continue
            for row in scope['results']:
                self.assertIsNone(row['complete_source_importance'])
                self.assertIsNone(row['empirical_importance'])
                self.assertEqual(row['importance_scope'],'authored_task_contributions_only')
        w=next(c for c in self.result['configurations'] if c['configuration_id']==W_CFG)
        self.assertIn('door_open_before_start',w['world_conditions'])
        self.assertTrue(any('after-each-cut' in a for a in w['assumptions']))


if __name__=='__main__':unittest.main()
