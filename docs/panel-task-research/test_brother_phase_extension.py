"""Reviewed Brother opt-in scenario safety and arithmetic regressions."""
import copy
import hashlib
import json
from pathlib import Path
import unittest
from hypothetical_panel_attention import load_attention_spec

FOLDER=Path(__file__).parent

class BrotherExtensionTests(unittest.TestCase):
    def test_published_scenario_has_explicit_selection_and_reviewed_route(self):
        spec=load_attention_spec(FOLDER)
        self.assertIn('brother_phase_extension',spec)
        extension=spec['brother_phase_extension']
        self.assertIs(type(extension['enabled']),bool)
        self.assertIs(extension['enabled'],True)
        self.assertEqual(extension['selected_route']['daily_conditions_retained'],
                         ['built_in_pattern','exactly_one_category_choice','successful_completion'])
        self.assertIn('already selected',extension['selected_route']['non_daily_condition'])
        self.assertIs(self.spec['brother_phase_extension']['enabled'],False)
        self.assertEqual(self.published_spec_sha256,
            hashlib.sha256((FOLDER/'hypothetical-panel-attention.json').read_bytes()).hexdigest())

    @classmethod
    def setUpClass(cls):
        from hypothetical_model import CASES
        from hypothetical_states import resolve_hypothetical_states
        from hypothetical_panel_attention import load_brother_provider
        cls.published_spec_sha256=hashlib.sha256((FOLDER/'hypothetical-panel-attention.json').read_bytes()).hexdigest()
        cls.spec=copy.deepcopy(load_attention_spec(FOLDER))
        cls.spec['brother_phase_extension']['enabled']=False
        cls.provider=load_brother_provider(FOLDER,CASES)
        states=resolve_hypothetical_states(FOLDER)
        cls.cfg=next(c for c in states['configurations'] if c.get('conditional_world_id')=='brother_xe9989_conditional_attention_v1')
        cls.records=[r for r in states['records'] if r['interface_id']==cls.cfg['interface_id']]

    def context(self,phase,profile='occasional',spec=None):
        from hypothetical_model import CASES
        from hypothetical_panel_attention import compile_conditional_context
        return compile_conditional_context(self.cfg,profile,phase,self.records,None,None,
                                           self.provider,spec or self.enabled(),CASES)

    def enabled(self):
        spec=copy.deepcopy(self.spec)
        spec['brother_phase_extension']['enabled']=True
        return spec

    def test_optout_is_identical_to_absent_extension(self):
        absent=copy.deepcopy(self.spec);absent.pop('brother_phase_extension')
        for phase in ('setup','day-to-day','debugging','maintenance'):
            self.assertEqual(self.context(phase,spec=self.spec),self.context(phase,spec=absent))

    def test_reference_allocations_match_independent_review_oracles(self):
        oracles={'occasional':(1.89,3.01573125,.97453125),
                 'prototype':(1.4175,8.3588203125,1.9712109375),
                 'repeat-production':(1.08,17.9029125,1.771875)}
        for profile,values in oracles.items():
            for phase,want in zip(('setup','debugging','maintenance'),values):
                context,audits=self.context(phase,profile)
                ref=next(c for c in context['cases'] if c['case_id']=='reference')['demand']
                self.assertAlmostEqual(ref['embroidery-brother-pr1000e/embroidering']['attention_minutes'],want)
                for name in ('pattern-type','pattern-category','pattern-list','pattern-edit'):
                    for case in context['cases']:
                        self.assertEqual(case['demand']['embroidery-brother-pr1000e/'+name],
                                         {'state_use_episodes':0,'attention_minutes':0})
                for name in ('embroidery-settings','finished-message'):
                    self.assertNotIn('embroidery-brother-pr1000e/'+name,ref)
                for audit in audits:
                    for receipt in audit['owner_receipts']:
                        self.assertAlmostEqual(receipt['allocated_attention_minutes']+receipt['unresolved_attention_minutes'],receipt['ui_budget_minutes'])
                        self.assertAlmostEqual(receipt['ui_budget_minutes']+receipt['other_active_minutes'],receipt['active_budget_minutes'])

    def test_partial_metrics_survive_projection_without_complete_score(self):
        from hypothetical_model import _project,_normalize,_steady_context
        contexts=[self.context(p)[0] for p in ('day-to-day','debugging','maintenance')]
        for context in [*contexts,_steady_context(contexts)]:
            scopes=_normalize(_project(context))
            running=next(r for s in scopes for r in s['results'] if r['screen_id']=='embroidering')
            self.assertFalse(running['owner_coverage_complete'])
            self.assertEqual(running['status'],'unresolved')
            self.assertIsNone(running['score'])
            self.assertIsNone(running['attention_minutes'])
            self.assertGreater(running['allocated_attention_minutes'],0)
            self.assertIsNone(running['state_use_episodes'])

    def test_daily_raw_contributions_and_receipts_are_unchanged(self):
        old,old_a=self.context('day-to-day',spec=self.spec)
        new,new_a=self.context('day-to-day')
        self.assertEqual(old['cases'],new['cases'])
        self.assertEqual(old_a,new_a)

    def test_matrix_binding_boundary_and_zero_conflicts_fail_closed(self):
        from hypothetical_panel_attention import _index_spec
        mutations=[lambda e:e['owner_phase_matrix']['setup'].pop(),
                   lambda e:e['owner_phase_matrix']['setup'].append(e['owner_phase_matrix']['setup'][0]),
                   lambda e:e['owner_phase_matrix']['setup'][0].update(states='UZZZUUU'),
                   lambda e:e['phase_zero_rules'].append(e['phase_zero_rules'][0]),
                   lambda e:e['new_non_daily_bindings'][0]['components'][0].update(share=float('nan')),
                   lambda e:e['new_non_daily_bindings'][0]['components'][0].update(state='PE'),
                   lambda e:e['new_non_daily_bindings'][0].update(phase='day-to-day'),
                   lambda e:e.update(part_id='baseline'),
                   lambda e:e.update(world_id='wazer_v7_conditional_attention_v1'),
                   lambda e:e['recovery_override'].update(final_resume_owner='faultfix'),
                   lambda e:e['selected_route'].update(daily_conditions_retained=[]),
                   lambda e:e['existing_daily_bindings_reused_exactly'][0]['components'][0].update(share=.9)]
        for mutate in mutations:
            spec=self.enabled();mutate(spec['brother_phase_extension'])
            with self.subTest(mutation=mutate):
                with self.assertRaises(ValueError):_index_spec(spec)

    def test_every_provider_budget_and_child_count_remains_unchanged(self):
        from brother_phase_extension import validate_extension
        before=copy.deepcopy(self.provider)
        validate_extension(self.enabled(),self.provider)
        total=0
        for profile,phases in self.provider['profiles'].items():
            for phase,cases in phases.items():
                for case in cases.values():
                    for owner in case['owners']:
                        self.assertGreaterEqual(owner['event_count'],0)
                        self.assertGreaterEqual(owner['active_budget_minutes'],owner['ui_budget_minutes'])
                        total+=1
        self.assertEqual(total,1035)
        self.assertEqual(before,self.provider)
        corrupt=copy.deepcopy(self.provider)
        corrupt['profiles']['occasional']['maintenance']['reference']['owners'].pop()
        with self.assertRaises(ValueError):validate_extension(self.enabled(),corrupt)

    def test_recurring_gaps_keep_phase_identity_and_all_recurring_owners(self):
        from hypothetical_model import _steady_context
        contexts=[self.context(p)[0] for p in ('day-to-day','debugging','maintenance')]
        steady=_steady_context(contexts)
        running=next(r for r in steady['compiled'] if r['record_key'].endswith('/embroidering'))
        gaps=running.get('unresolved_owner_phase_keys',[])
        self.assertIn('debugging|composite:embroidery.faultfix',gaps)
        self.assertIn('maintenance|composite:embroidery.serviceproof',gaps)
        self.assertIn('day-to-day|composite:embroidery.material',gaps)
        self.assertEqual(len(gaps),len(set(gaps)))
        # One owner identity may occur in several recurring phase contexts.
        synthetic=copy.deepcopy(contexts)
        for context in synthetic:
            row=next(r for r in context['compiled'] if r['record_key'].endswith('/embroidering'))
            row['unresolved_owner_ids']=['composite:embroidery.same-owner']
        result=_steady_context(synthetic)
        row=next(r for r in result['compiled'] if r['record_key'].endswith('/embroidering'))
        self.assertEqual(row['unresolved_owner_phase_keys'],[
            'day-to-day|composite:embroidery.same-owner',
            'debugging|composite:embroidery.same-owner',
            'maintenance|composite:embroidery.same-owner'])

    def test_conditional_timeline_exposes_exclusive_recovery_boundary_only_when_selected(self):
        from hypothetical_panel_attention import conditional_timelines
        for spec,want in ((self.spec,False),(self.enabled(),True)):
            audits=[a for phase in ('setup','day-to-day','debugging','maintenance')
                    for a in self.context(phase,spec=spec)[1]]
            timelines=conditional_timelines(self.cfg,'occasional',audits,None,self.provider)
            debugging=next(t for t in timelines if t['phase']=='debugging')
            self.assertEqual(sum('conditional_boundary_override' in a for a in debugging['actions']),3 if want else 0)
            if want:
                verify=next(a for a in debugging['actions'] if a['owner_id'].endswith('.verify'))
                self.assertIn('single final resume',verify['conditional_boundary_override'])
