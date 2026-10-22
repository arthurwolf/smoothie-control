"""Source-bound direct operating surfaces preserve unrelated holds."""
import copy
import json
import unittest
from pathlib import Path
from purpose_reviews import evaluate_purpose_reviews
FOLDER = Path(__file__).resolve().parent
TARGETS = {
 ('plasma-hypertherm-powermax-sync-lcd','power-supply-data'):('diagnostics','powermax-supply-data-purpose-20261021'),
 ('plasma-hypertherm-powermax-sync-lcd','rf-data'):('diagnostics','powermax-rf-data-purpose-20261021'),
 ('plasma-hypertherm-powermax-sync-lcd','feature-config'):('machine-settings','powermax-feature-config-purpose-20261021'),
}
class PowermaxPurposeTest(unittest.TestCase):
 def setUp(self):
  load=lambda n:json.loads((FOLDER/n).read_text())
  self.catalog,self.source=load('catalog.json'),load('source-catalog.json')
  self.reviews,self.document=load('taxonomy-review.json'),load('purpose-review-resolutions.json')
 def evaluate(self,document=None):
  return evaluate_purpose_reviews(FOLDER,self.catalog,self.source,self.reviews,self.document if document is None else document)
 def test_three_organizing_purposes_resolve_with_history_retained(self):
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
 def test_pdf_binding_and_separate_acceptance_limits(self):
  artifact=json.loads((FOLDER/'powermax-purpose-review.json').read_text())
  self.assertEqual(artifact['source']['pdf_sha256'],'925bedfa631c4dbaeb5805e36bd72e697c78541409fcc719734edad1f6a21f57')
  self.assertIn('Nonvolatile retention remains unknown',artifact['field_mapping_policy'])
  for identity,(_,resolution) in TARGETS.items():
   row=next(r for r in self.document['resolutions'] if r['id']==resolution)
   self.assertEqual(row['source']['pdf_sha256'],artifact['source']['pdf_sha256'])
   self.assertIn('inferred',' '.join(row['feature_annotations']))
 def test_independent_two_key_aggregate_remains_uncertain(self):
  self.assertEqual(self.evaluate()['screens'][('laser-epilog-zing-keypad','twokey')]['status'],'uncertain')
if __name__=='__main__':unittest.main()
