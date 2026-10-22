"""ICT N6 documentary purpose decisions preserve caller and child boundaries."""
import copy
import json
import unittest
from pathlib import Path
from purpose_reviews import evaluate_purpose_reviews
FOLDER = Path(__file__).resolve().parent
TARGETS = {
 ('pnp-ict-n6-neoden4-software','vision-align'):('work-coordinate','ict-n6-vision-align-purpose-20261022'),
 ('pnp-ict-n6-neoden4-software','system'):('machine-settings','ict-n6-system-purpose-20261022'),
}
class IctN6PurposeTest(unittest.TestCase):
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
 def test_source_version_and_exact_metadata_boundary(self):
  graph=json.loads((FOLDER.parents[1]/'docs/research/panel-research/data/pnp-ict-n6-neoden4-software.json').read_text())
  self.assertEqual((len(graph['screens']),len(graph['transitions'])),(27,39))
  self.assertIn('V0.9.4.0',graph['identity']['version']);self.assertIn('unknown',graph['identity']['software_firmware'])
  self.assertNotIn('p.45',graph['identity']['machine']);self.assertNotIn('ships',graph['identity']['machine'])
  artifact=json.loads((FOLDER/'ict-n6-purpose-source-followup.json').read_text())
  self.assertEqual(artifact['primary_source']['pictured_application_current_version'],'V0.9.4.0')
  self.assertIn('inference',artifact['records'][0]['t20_boundary'])
  pointers=[r['pointer'] for r in artifact['source_metadata_correction_for_parent']['graph_fields_to_correct_as_source_metadata_only']]
  self.assertIn('/identity/machine',pointers);self.assertNotIn('/identity/identity',pointers)
 def test_source_pdf_and_figure_bindings(self):
  artifact=json.loads((FOLDER/'ict-n6-purpose-source-followup.json').read_text())
  self.assertEqual(artifact['primary_source']['sha256'],'cb3c8184a57ff796b2b1427872f3bc72a52c84077e712f03354b5ac7ce06c7c4')
  self.assertEqual([r['source_pdf_image_object'] for r in artifact['source_inputs'] if 'path' in r],[107,212])
  for identity,(_,resolution) in TARGETS.items():
   row=next(r for r in self.document['resolutions'] if r['id']==resolution)
   self.assertEqual(row['source']['pdf_sha256'],artifact['primary_source']['sha256'])
 def test_unrelated_hold_remains_active(self):
  self.assertEqual(self.evaluate()['screens'][('laser-epilog-zing-keypad','twokey')]['status'],'uncertain')
if __name__=='__main__':unittest.main()
