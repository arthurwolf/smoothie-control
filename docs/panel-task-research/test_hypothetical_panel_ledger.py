"""Owner-part conservation tests for conditional analytical attention."""
import copy
import unittest

from hypothetical_panel_ledger import compile_owner
from hypothetical_scoring import scope_raw


class OwnerPartLedgerTests(unittest.TestCase):
    def setUp(self):
        self.keys={'panel:a':'panel/a','panel:b':'panel/b','panel:c':'panel/c'}
        self.part=[dict(part_id='baseline',event_count=10,
                        active_budget_minutes=50,ui_budget_minutes=20)]
        self.binding=dict(owner_id='canonical:task',part_id='baseline',components=[
            dict(component_id='shared',ui_share=.2,participation='required',members=[
                dict(state_id='panel:a',role='read'),dict(state_id='panel:b',role='read')])])

    def compile(self,parts=None,bindings=None,**kwargs):
        if parts is None:parts=self.part
        if bindings is None:bindings={'baseline':self.binding}
        return compile_owner('canonical:task',parts,bindings,self.keys,**kwargs)

    def raw(self,episode):
        records=[dict(record_key=key,disposition='modelled',
                      explicit_nonuse_reason='Bound but zero in the named case.')
                 for key in self.keys.values()]
        ledger=dict(scope=dict(horizon_unit='day',horizon_length=30),
                    policy=dict(frequency_metric='state_use_episodes',episode_phase_policy='one_phase_per_episode',selected_case_id='reference'),
                    records=records,episodes=[episode],parameter_priors={},
                    cases=[dict(case_id='reference',parameter_overrides={})])
        return scope_raw(ledger)['cases'][0]

    def test_full_allocation_roundoff_cannot_emit_negative_unresolved_attention(self):
        parts=[dict(part_id='baseline',event_count=3,active_budget_minutes=15.12,ui_budget_minutes=7.56)]
        binding=copy.deepcopy(self.binding)
        binding['components'][0].update(ui_share=1,members=[dict(state_id='panel:a',role='read')])
        _,receipt=self.compile(parts,{'baseline':binding})
        self.assertEqual(receipt['unresolved_attention_minutes'],0)
        self.assertLessEqual(receipt['allocated_attention_minutes'],7.56)

    def test_required_sequential_members_both_get_one_episode(self):
        episode,receipt=self.compile()
        raw=self.raw(episode)
        for key in ('panel/a','panel/b'):
            self.assertEqual(raw['demand'][key]['state_use_episodes'],10)
            self.assertAlmostEqual(raw['demand'][key]['attention_minutes'],2)
        self.assertAlmostEqual(receipt['unresolved_attention_minutes'],16)

    def test_unequal_part_counts_do_not_inherit_parent_event_count(self):
        parts=[dict(part_id='baseline',event_count=10,active_budget_minutes=42,ui_budget_minutes=16),
               dict(part_id='input',event_count=2,active_budget_minutes=8,ui_budget_minutes=4)]
        input_binding=dict(owner_id='canonical:task',part_id='input',components=[
            dict(component_id='input',ui_share=.75,participation='required',members=[dict(state_id='panel:c',role='read')]),
            dict(component_id='menu',ui_share=.1,participation='required',members=[dict(state_id='panel:a',role='read')])])
        episode,receipt=self.compile(parts,{'input':input_binding})
        raw=self.raw(episode)
        self.assertEqual(episode['event_count'],10)
        self.assertEqual(raw['demand']['panel/c']['state_use_episodes'],2)
        self.assertAlmostEqual(raw['demand']['panel/c']['attention_minutes'],3)
        self.assertAlmostEqual(raw['demand']['panel/a']['attention_minutes'],.4)
        self.assertAlmostEqual(receipt['unresolved_attention_minutes'],16.6)
        self.assertAlmostEqual(raw['audit']['other_unclassified_active_minutes'],30)

    def test_state_in_two_parts_gets_union_use_not_sum(self):
        parts=[dict(part_id='baseline',event_count=10,active_budget_minutes=20,ui_budget_minutes=10),
               dict(part_id='extra',event_count=4,active_budget_minutes=8,ui_budget_minutes=4)]
        extra=dict(owner_id='canonical:task',part_id='extra',components=[
            dict(component_id='more',ui_share=1,participation='required',members=[dict(state_id='panel:a',role='read')])])
        episode,_=self.compile(parts,{'baseline':self.binding,'extra':extra})
        raw=self.raw(episode)
        self.assertEqual(raw['demand']['panel/a']['state_use_episodes'],10)
        self.assertAlmostEqual(raw['demand']['panel/a']['attention_minutes'],5)

    def test_optional_off_reference_on_preserve_ui_budget(self):
        optional=copy.deepcopy(self.binding)
        optional['components'][0].update(participation='optional',optional_cohort_id='edits',ui_share=.6)
        results=[]
        for p in (0,.5,1):
            episode,receipt=self.compile(bindings={'baseline':optional},
                                          optional_probabilities={'edits':p})
            raw=self.raw(episode)
            self.assertAlmostEqual(raw['audit']['ui_budget_minutes'],20)
            self.assertAlmostEqual(receipt['allocated_attention_minutes'],12*p)
            results.append(raw['demand']['panel/a']['state_use_episodes'])
        self.assertEqual(results,[0,5,10])

    def test_joint_optional_cohort_switches_members_together(self):
        binding=dict(owner_id='canonical:task',part_id='baseline',components=[
            dict(component_id='a',ui_share=.6,participation='optional',optional_cohort_id='edits',members=[dict(state_id='panel:a',role='edit')]),
            dict(component_id='b',ui_share=.4,participation='optional',optional_cohort_id='edits',members=[dict(state_id='panel:b',role='edit')])])
        episode,receipt=self.compile(bindings={'baseline':binding},optional_probabilities={'edits':.5})
        for branch in episode['alternatives']:
            self.assertEqual('panel/a' in branch['active_state_keys'],
                             'panel/b' in branch['active_state_keys'])
        self.assertAlmostEqual(receipt['allocated_attention_minutes'],10)
        self.assertAlmostEqual(receipt['unresolved_attention_minutes'],10)

    def test_alias_screenshot_does_not_double_weight_or_visits(self):
        duplicate=copy.deepcopy(self.binding)
        duplicate['components'][0]['members'].append(dict(state_id='panel:a-image',role='read'))
        episode,_=self.compile(bindings={'baseline':duplicate},aliases={'panel:a-image':'panel:a'})
        raw=self.raw(episode)
        self.assertAlmostEqual(raw['demand']['panel/a']['attention_minutes'],2)
        self.assertEqual(raw['demand']['panel/a']['state_use_episodes'],10)

    def test_zero_ui_physical_work_stays_off_screen(self):
        parts=[dict(part_id='baseline',event_count=10,active_budget_minutes=50,ui_budget_minutes=0)]
        episode,receipt=self.compile(parts)
        raw=self.raw(episode)
        self.assertEqual(receipt['other_active_minutes'],50)
        self.assertEqual(raw['audit']['allocated_attention_minutes'],0)
        self.assertEqual(raw['demand']['panel/a']['state_use_episodes'],0)

    def test_missing_owner_part_binding_fails(self):
        bad=copy.deepcopy(self.binding);bad['part_id']='missing'
        with self.assertRaises(ValueError):self.compile(bindings={'missing':bad})

    def test_overbooked_component_shares_fail(self):
        bad=copy.deepcopy(self.binding)
        bad['components'].append(dict(component_id='extra',ui_share=.9,participation='required',
                                      members=[dict(state_id='panel:c',role='read')]))
        with self.assertRaises(ValueError):self.compile(bindings={'baseline':bad})

    def test_zero_share_cannot_forge_phase_coverage(self):
        bad=copy.deepcopy(self.binding);bad['components'][0]['ui_share']=0
        with self.assertRaises(ValueError):self.compile(bindings={'baseline':bad})

    def test_unknown_state_and_invalid_budget_fail_closed(self):
        bad=copy.deepcopy(self.binding);bad['components'][0]['members'][0]['state_id']='panel:missing'
        with self.assertRaises(ValueError):self.compile(bindings={'baseline':bad})
        parts=[dict(part_id='baseline',event_count=0,active_budget_minutes=1,ui_budget_minutes=0)]
        with self.assertRaises(ValueError):self.compile(parts=parts)


if __name__=='__main__':unittest.main()
