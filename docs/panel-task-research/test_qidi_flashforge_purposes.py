"""Source-bound purposes preserve history and reject stale evidence."""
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
 ('fdm-qidi-q1-pro-touch','calibration'):('calibration-procedure-selection','qidi-q1-calibration-procedure-selection-20261022'),
}
class QidiFlashforgePurposeTest(unittest.TestCase):
 def setUp(self):
  load=lambda n:json.loads((FOLDER/n).read_text())
  self.catalog,self.source=load('catalog.json'),load('source-catalog.json')
  self.reviews,self.document=load('taxonomy-review.json'),load('purpose-review-resolutions.json')
  self.mapping=load('mapping.json')
  # Exercise authoritative edits without writing parent-owned generated outputs.
  self.catalog=copy.deepcopy(self.catalog)
  calibration=next(c for c in self.source['categories'] if c['id']=='calibration')
  next(c for c in self.catalog['categories'] if c['id']=='calibration')['types']=copy.deepcopy(calibration['types'])
  correction=next(c for c in self.mapping['corrections'] if (c['interface_id'],c['screen_id'])==('fdm-qidi-q1-pro-touch','calibration'))
  screen=next(r for r in self.catalog['screens'] if (r['interface_id'],r['screen_id'])==('fdm-qidi-q1-pro-touch','calibration'))
  screen.update(category_id=correction['category_id'],type_id=correction['type_id'])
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
 def test_calibration_taxonomy_and_conservative_mapping(self):
  type_row=next(t for c in self.source['categories'] for t in c['types'] if t['id']=='calibration-procedure-selection')
  self.assertIn('two or more distinct named',type_row['definition'])
  self.assertTrue(type_row['exclude']);self.assertIn('title alone',type_row['qualification'])
  mapping=next(r for r in self.mapping['screen_types'] if r['type_id']==type_row['id'])
  for field in ('usage_tags','canonical_task_ids','supplemental_canonical_tasks'):
   self.assertEqual(mapping[field],[])
  self.assertIn('unknown',mapping['unmapped_reason']);self.assertIn('redistribut',mapping['rationale'])
  raw=next(r for r in self.source['screens'] if (r['interface_id'],r['screen_id'])==('fdm-qidi-q1-pro-touch','calibration'))
  self.assertEqual((raw['category_id'],raw['type_id']),('jobs','job-control'))
  self.assertEqual([c['screen_id'] for c in self.mapping['corrections'] if c['type_id']==type_row['id']],['calibration'])
 def test_calibration_stale_source_image_or_type_restores_exact_hold(self):
  identity=('fdm-qidi-q1-pro-touch','calibration');reference=self.evaluate()
  for field in ('artifact','html','image','definition'):
   with self.subTest(field=field):
    document=copy.deepcopy(self.document)
    resolution=next(r for r in document['resolutions'] if r['id']==TARGETS[identity][1])
    if field=='artifact':resolution['source']['artifact_sha256']='0'*64
    elif field=='html':resolution['source']['files'][0]['sha256']='0'*64
    elif field=='image':resolution['source']['images'][0]['sha256']='0'*64
    else:resolution['type_definition_sha256']='0'*64
    result=self.evaluate(document);state=result['screens'][identity]
    self.assertTrue(result['errors']);self.assertEqual(state['status'],'uncertain')
    self.assertEqual(state['active_uncertainty_reasons'],['Composite bed/platform leveling and input-shaping page lacks a unique existing subtype.'])
    self.assertEqual({k for k in result['screens'] if result['screens'][k]!=reference['screens'][k]},{identity})
if __name__=='__main__':unittest.main()
