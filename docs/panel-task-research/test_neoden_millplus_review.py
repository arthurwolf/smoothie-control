"""Source-qualified functional decisions preserve hardware-reference exclusions."""
import json
import unittest
from pathlib import Path
ROOT=Path(__file__).parent
NEO='pnp-neoden-neoden7';MILL='cnc-heidenhain-millplus-v33x-1998'
def read(f):return json.loads((ROOT/f).read_text())
class NeodenMillplusReviewTests(unittest.TestCase):
 def test_every_active_duplicate_has_consistent_source_decision(self):
  expected={(NEO,'system'):('retain','machine-settings'),(MILL,'fst-entry'):('correct','process-settings')}
  for k in ['vision-align','mount-config','manual-test']:expected[(NEO,k)]=('uncertain',None)
  for k in ['rcu','control-panel','pc-keyboard']:expected[(MILL,k)]=('uncertain',None)
  seen=set()
  for group in read('taxonomy-review.json'):
   for row in group['reviewed']:
    key=(row['interface_id'],row['screen_id'])
    if key not in expected:continue
    verdict,typ=expected[key];self.assertEqual(row['verdict'],verdict)
    if typ:self.assertEqual(row['current_type_id'],typ)
    self.assertTrue(row['source_evidence']);self.assertIn('previous_review',row);seen.add(key)
  self.assertEqual(seen,set(expected))
 def test_physical_figures_never_become_display_allocations(self):
  catalog={(x['interface_id'],x['screen_id']):x for x in read('catalog.json')['screens']}
  for name in ['rcu','control-panel','pc-keyboard']:
   self.assertEqual(catalog[(MILL,name)]['entity_kind'],'physical-reference')
   scores=[x for x in read('scores.json') if (x['interface_id'],x['screen_id'])==(MILL,name)]
   self.assertTrue(scores)
   for score in scores:
    self.assertIsNone(score['screen_score'])
    self.assertIsNone(score['functional_type_proxy_score'])
  corrections=[x for x in read('mapping.json')['corrections'] if (x['interface_id'],x['screen_id'])==(MILL,'fst-entry')]
  self.assertEqual(len(corrections),1)
  self.assertEqual((corrections[0]['category_id'],corrections[0]['type_id']),('process','process-settings'))
