"""Source-bound QIDI and Flashforge decisions retain composite holds."""
import copy
import json
import unittest
from pathlib import Path
from purpose_reviews import evaluate_purpose_reviews
FOLDER = Path(__file__).resolve().parent
TARGETS = {
 ('fdm-qidi-q1-pro-touch','settings'):('navigation','qidi-q1-settings-organizing-purpose-20261020'),
 ('fdm-flashforge-adventurer-5m-pro-wiki','name'):('machine-settings','flashforge-name-organizing-purpose-20261020'),
 ('fdm-qidi-q2-touch','settings-common'):('machine-settings','qidi-q2-common-organizing-purpose-20261020'),
}
class QidiFlashforgePurposeTest(unittest.TestCase):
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
    document=copy.deepcopy(self.document);next(r for r in document['resolutions'] if r['id']==resolution)['source']['artifact_sha256']='0'*64
    result=self.evaluate(document);self.assertTrue(result['errors']);self.assertEqual(result['screens'][identity]['status'],'uncertain');self.assertEqual({k for k in result['screens'] if result['screens'][k]!=reference['screens'][k]},{identity})
 def test_composite_controls_keep_exact_current_pair_and_hold(self):
  for identity,category,type_id in [(('fdm-qidi-q1-pro-touch','calibration'),'calibration','thermal-motion-calibration'),(('fdm-qidi-q2-touch','control'),'overview','navigation')]:
   row=next(r for r in self.catalog['screens'] if (r['interface_id'],r['screen_id'])==identity)
   self.assertEqual((row['category_id'],row['type_id']),(category,type_id))
   self.assertEqual(self.evaluate()['screens'][identity]['status'],'uncertain')
if __name__=='__main__':unittest.main()
