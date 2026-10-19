"""Documentary embroidery selection remains one bounded alternative owner route."""
import json
import unittest
from pathlib import Path
from allocation_pilot import generate_model

ROOT=Path(__file__).parent

class BrotherSelectionAllocationTests(unittest.TestCase):
    def test_tutorial_route_preserves_parent_budget_and_unknown_complete_scores(self):
        path=ROOT/'embroidery-brother-pattern-selection-allocation-model.json'
        data=generate_model(path)
        model=data['model']
        self.assertEqual(model['owner_ledger'],'composite')
        self.assertEqual((model['usage_task_id'],model['machine_id'],model['phase']),('embroidery.select','embroidery','day-to-day'))
        self.assertEqual(len(data['results']),3)
        self.assertEqual(len(data['configurations']),1)
        self.assertEqual(data['configurations'][0]['state_sequence'],['pattern-type','pattern-category','pattern-list','pattern-edit'])
        self.assertEqual(model['configurations'][0]['edge_ids'],['t001','t002','t003'])
        self.assertIn('subcategory',model['configurations'][0]['requirement'])
        for row in data['results']:
            self.assertEqual(len(row['states']),4)
            self.assertTrue(all(state['screen_score'] is None for state in row['states']))
            for i in (0,1):
                self.assertAlmostEqual(row['allocated_panel_minutes'][i]+row['unresolved_panel_minutes'][i],row['parent_panel_minutes'][i])
                self.assertAlmostEqual(row['allocated_panel_minutes'][i],row['parent_panel_minutes'][i]*0.1)
                self.assertGreater(row['unresolved_panel_minutes'][i],0)
        registry=json.loads((ROOT/'screen-allocation-registry.json').read_text())
        matching=[]
        for name in registry['models']:
            item=json.loads((ROOT/name).read_text())
            if (item['interface_id'],item['usage_task_id'])==('embroidery-brother-pr1000e','embroidery.select'):matching.append(name)
        self.assertEqual(matching,[path.name])
        self.assertTrue(any('complete' in x for x in model['limits']))
