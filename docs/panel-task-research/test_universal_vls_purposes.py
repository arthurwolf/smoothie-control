"""Universal VLS documentary organizers preserve existing pairs and unrelated holds."""
import copy
import json
import unittest
from pathlib import Path
from purpose_reviews import evaluate_purpose_reviews
FOLDER = Path(__file__).resolve().parent
TARGETS = {
 ('laser-universal-vls-ucp-2008','system'):('machine-settings','universal-vls-system-purpose-20261022'),
 ('laser-universal-vls-ucp-2008','diagnostics'):('diagnostics','universal-vls-diagnostics-purpose-20261022'),
 ('laser-universal-vls-ucp-2008','printer-driver'):('process-settings','universal-vls-printer-driver-purpose-20261022'),
}
class UniversalVlsPurposeTest(unittest.TestCase):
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
  artifact=json.loads((FOLDER/'universal-vls-purpose-source-followup.json').read_text())
  self.assertEqual(artifact['primary_sources'][0]['sha256'],'02bbed41f4bbabd2ae8d276602bae748cf8f37f4b09514acea572885f27028ff')
  for identity,(_,resolution) in TARGETS.items():
   row=next(r for r in self.document['resolutions'] if r['id']==resolution)
   self.assertEqual(row['source']['pdf_sha256'],artifact['primary_sources'][0]['sha256'])
   self.assertEqual(row['effective_type_id'],TARGETS[identity][0])
  driver=next(r for r in artifact['records'] if r['screen_id']=='printer-driver')
  self.assertIn('Engraving Field only',driver['image_binding']['scope'])
  self.assertTrue(any('PLS-only' in text for text in driver['applicability_limits']))
 def test_raw_driver_baseline_is_distinct_from_effective_pair(self):
  raw=next(r for r in self.source['screens'] if (r['interface_id'],r['screen_id'])==('laser-universal-vls-ucp-2008','printer-driver'))
  effective=next(r for r in self.catalog['screens'] if (r['interface_id'],r['screen_id'])==('laser-universal-vls-ucp-2008','printer-driver'))
  self.assertEqual((raw['category_id'],raw['type_id']),('jobs','job-control'))
  self.assertEqual((effective['category_id'],effective['type_id']),('process','process-settings'))
 def test_page33_source_metadata_uses_exact_footer(self):
  graph=json.loads((FOLDER.parents[1]/'docs/research/panel-research/data/laser-universal-vls-ucp-2008.json').read_text())
  note=graph['sources'][0]['printed_page_offset_note']
  self.assertIn('PDF p.33 = 51',note);self.assertNotIn('PDF p.33 = 53',note)
 def test_independent_two_key_aggregate_remains_uncertain(self):
  self.assertEqual(self.evaluate()['screens'][('laser-epilog-zing-keypad','twokey')]['status'],'uncertain')
if __name__=='__main__':unittest.main()
