"""Source-bound direct operating surfaces preserve unrelated holds."""
import copy
import json
import unittest
from pathlib import Path
from purpose_reviews import evaluate_purpose_reviews
FOLDER = Path(__file__).resolve().parent
TARGETS = {
 ('cnc-fanuc-20ta-crt-mdi-1994','ofs-opr'):('manual_operation','fanuc-20ta-operator-purpose-20261021'),
 ('cnc-fanuc-30i-lathe-2004','opr'):('manual_operation','fanuc-30i-operator-purpose-20261021'),
}
class FanucOperatorPurposeTest(unittest.TestCase):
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
 def test_exact_source_variant_boundaries_are_retained(self):
  artifact=json.loads((FOLDER/'fanuc-operator-purpose-review.json').read_text())
  records={row['screen_id']:row for row in artifact['decisions']}
  self.assertEqual(records['opr']['baseline']['source_screen_pointer_in_packet_json'],'/screens/17')
  self.assertIn('without manual handle feed',records['opr']['documented_surface_boundary'])
  self.assertIn('not be attributed',records['opr']['documented_surface_boundary'])
  self.assertEqual(records['ofs-opr']['baseline']['source_screen_pointer_in_packet_json'],'/screens/27')
  self.assertEqual(records['ofs-opr']['pdf_pages'],[259,456,457])
  for identity in TARGETS:
   screen=next(row for row in self.source['screens'] if (row['interface_id'],row['screen_id'])==identity)
   self.assertEqual(screen['type_id'],'status')
 def test_independent_two_key_aggregate_remains_uncertain(self):
  self.assertEqual(self.evaluate()['screens'][('laser-epilog-zing-keypad','twokey')]['status'],'uncertain')
if __name__=='__main__':unittest.main()
