"""Documented WAZER selector access consumes one existing composite budget only."""
import json
import unittest
from pathlib import Path
from allocation_pilot import generate_model

ROOT=Path(__file__).parent

class WazerSelectionAllocationTests(unittest.TestCase):
    def test_source_route_preserves_parent_budget_and_unknown_complete_scores(self):
        path=ROOT/'waterjet-wazer-file-selection-allocation-model.json'
        data=generate_model(path)
        model=data['model']
        self.assertEqual(model['owner_ledger'],'composite')
        self.assertEqual((model['usage_task_id'],model['machine_id'],model['phase']),('waterjet.select','waterjet','day-to-day'))
        self.assertEqual(len(data['results']),3)
        self.assertEqual(len(data['configurations']),1)
        self.assertEqual(data['configurations'][0]['state_sequence'],['main-menu','file-select'])
        self.assertEqual(model['configurations'][0]['edge_ids'],['w001'])
        self.assertIn('No file is confirmed',model['configurations'][0]['requirement'])
        for row in data['results']:
            self.assertEqual(len(row['states']),2)
            self.assertTrue(all(state['screen_score'] is None for state in row['states']))
            for i in (0,1):
                self.assertAlmostEqual(row['allocated_panel_minutes'][i]+row['unresolved_panel_minutes'][i],row['parent_panel_minutes'][i])
                self.assertAlmostEqual(row['allocated_panel_minutes'][i],row['parent_panel_minutes'][i]*0.1)
                self.assertGreater(row['unresolved_panel_minutes'][i],0)
        registry=json.loads((ROOT/'screen-allocation-registry.json').read_text())
        matching=[]
        for name in registry['models']:
            item=json.loads((ROOT/name).read_text())
            if (item['interface_id'],item['usage_task_id'])==('waterjet-wazer-v7','waterjet.select'):matching.append(name)
        self.assertEqual(matching,[path.name])
        graph=json.loads((ROOT.parent/'research/panel-research/data/waterjet-wazer-v7.json').read_text())
        self.assertEqual(model['configurations'][0]['rationale']['source_edges'],[graph['transitions'][0]])
        self.assertEqual(graph['transitions'][0]['to'],'file-select')
        self.assertTrue(any('complete' in x for x in model['limits']))
