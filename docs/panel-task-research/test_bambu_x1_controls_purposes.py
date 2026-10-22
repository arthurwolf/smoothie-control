"""Source-bound direct operating surfaces preserve unrelated holds."""
import copy
import json
import unittest
from pathlib import Path
from purpose_reviews import evaluate_purpose_reviews
FOLDER = Path(__file__).resolve().parent
TARGETS = {('fdm-bambu-x1c-touch','controls.nozzle-extruder'):('manual_operation','bambu-x1-nozzle-extruder-purpose-20261021')}
class BambuX1ControlsPurposeTest(unittest.TestCase):
 def setUp(self):
  load=lambda n:json.loads((FOLDER/n).read_text())
  self.catalog,self.source=load('catalog.json'),load('source-catalog.json')
  self.reviews,self.document=load('taxonomy-review.json'),load('purpose-review-resolutions.json')
 def evaluate(self,document=None):
  return evaluate_purpose_reviews(FOLDER,self.catalog,self.source,self.reviews,self.document if document is None else document)
 def test_two_organizing_purposes_resolve_with_history_retained(self):
  result=self.evaluate();self.assertEqual(result['errors'],[])
  for identity,(type_id,resolution) in TARGETS.items():
   with self.subTest(identity=identity):
    screen=next(r for r in self.catalog['screens'] if (r['interface_id'],r['screen_id'])==identity)
    self.assertEqual(screen['type_id'],type_id);self.assertEqual(screen['entity_kind_review_status'],'legacy-unverified')
    state=result['screens'][identity];self.assertEqual(state['status'],'resolved');self.assertTrue(state['historical_uncertainty_reasons']);self.assertEqual(state['active_uncertainty_reasons'],[]);self.assertIn(resolution,state['validated_resolutions'])
 def test_stale_evidence_restores_only_corresponding_hold(self):
  reference=self.evaluate()
  for identity,(_,resolution) in TARGETS.items():
   with self.subTest(identity=identity):
    document=copy.deepcopy(self.document);matches=[r for r in document['resolutions'] if r['id']==resolution];self.assertEqual(len(matches),1);matches[0]['source']['artifact_sha256']='0'*64
    result=self.evaluate(document);self.assertTrue(result['errors']);self.assertEqual(result['screens'][identity]['status'],'uncertain');self.assertEqual({k for k in result['screens'] if result['screens'][k]!=reference['screens'][k]},{identity})
 def test_parent_hub_remains_uncertain_and_child_scope_is_bounded(self):
  self.assertEqual(self.evaluate()['screens'][('fdm-bambu-x1c-touch','controls')]['status'],'uncertain')
  artifact=json.loads((FOLDER/'bambu-x1-controls-purpose-review.json').read_text())
  self.assertEqual(artifact['screen_id'],'controls.nozzle-extruder')
  self.assertIn('separate child states',artifact['scope_boundary'])
  self.assertIn('X1E',artifact['limits'])
 def test_independent_two_key_aggregate_remains_uncertain(self):
  self.assertEqual(self.evaluate()['screens'][('laser-epilog-zing-keypad','twokey')]['status'],'uncertain')
if __name__=='__main__':unittest.main()
