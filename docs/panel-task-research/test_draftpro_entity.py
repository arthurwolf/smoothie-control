import json,unittest
from pathlib import Path
P=Path(__file__).parent
I='plotter-hp-7570a-draftpro-pushbutton-led-panel-1986'
class DraftProEntity(unittest.TestCase):
 def test_reset_is_retained_physical_reference(self):
  d=json.loads((P/'catalog.json').read_text())
  r=next(s for s in d['screens'] if s['interface_id']==I and s['screen_id']=='reset-in')
  self.assertEqual(r['entity_kind'],'physical-reference')
  self.assertEqual(r['type_id'],'confirmation')
  self.assertTrue(r['image']['exists'])
  self.assertEqual(next(s for s in d['screens'] if s['interface_id']==I and s['screen_id']=='enter-armed')['entity_kind'],'screen-state')
 def test_reset_has_no_screen_demand_or_importance(self):
  rows=[s for s in json.loads((P/'scores.json').read_text()) if s['interface_id']==I and s['screen_id']=='reset-in']
  self.assertEqual(len(rows),6)
  for r in rows:
   self.assertIsNone(r['functional_type_proxy_score']);self.assertIsNone(r['visits']);self.assertIsNone(r['panel_minutes']);self.assertEqual(r['task_ids'],[])
