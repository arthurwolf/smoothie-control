"""Distinct Siemens manual figures must not acquire an invented connecting route."""
import hashlib
import json
import unittest
from pathlib import Path
ROOT=Path(__file__).parent
ID='lathe-siemens-802dsl-manual-machine-plus-2009'
NEW='thread_final_infeed'
def read(f):return json.loads((ROOT/f).read_text())
class SiemensThreadBoundaryTests(unittest.TestCase):
 def test_execute_identity_image_and_incoming_edge_are_preserved(self):
  graph=json.loads((ROOT.parent/'research/panel-research/data'/f'{ID}.json').read_text())
  screens={x['id']:x for x in graph['screens']}
  old=screens['thread_infeed'];new=screens[NEW]
  self.assertEqual(old['title'],'Execute thread recut')
  self.assertIn('OK',old['labels'])
  self.assertIn('previous_evidence',old['identity_correction'])
  self.assertEqual(hashlib.sha256((ROOT.parent/'research/panel-research'/old['image']['src']).read_bytes()).hexdigest(),'37a19c391beb98156cc381582820be0f8e5378d604b3455b7ab2173d3ce1c42b')
  edge=next(e for e in graph['transitions'] if e['id']=='t42')
  self.assertEqual((edge['from'],edge['to'],edge['action']),('thread_repair_dlg','thread_infeed','Accept angle then OK'))
  self.assertFalse(any(NEW in (e['from'],e['to']) for e in graph['transitions']))
  self.assertIn('Partial dialog',new['image']['note'])
  self.assertEqual(new['labels'],['Thread final cut','Infeed for Final cut'])
  self.assertIn('83',new['image']['locator'])
  self.assertEqual(hashlib.sha256((ROOT.parent/'research/panel-research'/new['image']['src']).read_bytes()).hexdigest(),'dc46bd9900183b23d972e7bb6ac2d4672b2c872ac3153e826cd855d178c3d17f')
 def test_documentary_infeed_is_ineligible_and_execution_type_is_corrected(self):
  records=read('hypothetical-state-assumptions.json')['records']
  state=next(x for x in records if (x['interface_id'],x['screen_id'])==(ID,NEW))
  self.assertEqual(state['entity_status'],'unresolved')
  self.assertEqual(state['task_ids'],[])
  self.assertEqual(state['compatible_configuration_ids'],[])
  self.assertTrue(all(state['state_id'] not in c['eligible_state_ids'] for c in read('hypothetical-configurations.json')['configurations']))
  correction=next(x for x in read('mapping.json')['corrections'] if (x['interface_id'],x['screen_id'])==(ID,'thread_infeed'))
  self.assertEqual((correction['category_id'],correction['type_id']),('jobs','job-control'))
  for group in read('taxonomy-review.json'):
   for row in group['reviewed']:
    if row['interface_id']==ID and row['screen_id']=='thread_infeed':self.assertEqual(row['verdict'],'correct')
