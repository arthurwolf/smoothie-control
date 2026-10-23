"""Draft source-bound Siemens TSM correction and purpose acceptance."""
import copy
import json
import unittest
from pathlib import Path
from purpose_reviews import evaluate_purpose_reviews
FOLDER=Path(__file__).resolve().parent
TARGETS={('cnc-siemens-808d-milling-ppu','tsm-window'):'siemens-808d-tsm-manual-operation-purpose-20261022',('cnc-siemens-sinumerik-one-or-840d-sl','tsm'):'siemens-operate2015-tsm-manual-operation-purpose-20261022'}
class SiemensTsmPurposeTest(unittest.TestCase):
 def setUp(self):
  load=lambda name:json.loads((FOLDER/name).read_text())
  self.catalog,self.source,self.reviews,self.document,self.mapping=[load(n) for n in ['catalog.json','source-catalog.json','taxonomy-review.json','purpose-review-resolutions.json','mapping.json']]
  self.catalog=copy.deepcopy(self.catalog)
  for identity in TARGETS:
   correction=next((x for x in self.mapping['corrections'] if (x['interface_id'],x['screen_id'])==identity),None)
   if correction:
    next(x for x in self.catalog['screens'] if (x['interface_id'],x['screen_id'])==identity).update(category_id=correction['category_id'],type_id=correction['type_id'])
 def evaluate(self,doc=None):return evaluate_purpose_reviews(FOLDER,self.catalog,self.source,self.reviews,self.document if doc is None else doc)
 def test_exact_two_forms_resolve_without_entity_acceptance(self):
  result=self.evaluate();self.assertEqual(result['errors'],[])
  for identity,rid in TARGETS.items():
   with self.subTest(identity=identity):
    screen=next(x for x in self.catalog['screens'] if (x['interface_id'],x['screen_id'])==identity)
    self.assertEqual((screen['category_id'],screen['type_id']),('process','manual_operation'));self.assertEqual(screen['entity_kind_review_status'],'legacy-unverified');self.assertEqual(screen['image']['type'],'screenshot')
    state=result['screens'][identity];self.assertEqual(state['status'],'resolved');self.assertEqual(state['active_uncertainty_reasons'],[]);self.assertTrue(state['historical_uncertainty_reasons']);self.assertIn(rid,state['validated_resolutions'])
 def test_stale_bindings_restore_only_exact_historical_hold(self):
  reference=self.evaluate()
  for identity,rid in TARGETS.items():
   hold=[x['reason'] for g in self.reviews for x in g['reviewed'] if (x.get('interface_id'),x.get('screen_id'))==identity and x.get('verdict')=='uncertain']
   for field in ['artifact','pdf','pages','type','baseline']:
    with self.subTest(identity=identity,field=field):
     doc=copy.deepcopy(self.document);row=next(x for x in doc['resolutions'] if x['id']==rid)
     if field=='artifact':row['source']['artifact_sha256']='0'*64
     elif field=='pdf':row['source']['pdf_sha256']='0'*64
     elif field=='pages':row['source']['pdf_pages']=[1]
     elif field=='type':row['type_definition_sha256']='0'*64
     else:row['baseline_screen_sha256']='0'*64
     result=self.evaluate(doc);self.assertTrue(result['errors']);self.assertEqual(result['screens'][identity]['status'],'uncertain');self.assertEqual(result['screens'][identity]['active_uncertainty_reasons'],hold);self.assertEqual({k for k in result['screens'] if result['screens'][k]!=reference['screens'][k]},{identity})
if __name__=='__main__':unittest.main()
