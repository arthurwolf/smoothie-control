import pathlib,sys,unittest
sys.path.insert(0,str(pathlib.Path(__file__).resolve().parent))
import verify_r30_p13_current_round as v
class TestCurrent(unittest.TestCase):
 @classmethod
 def setUpClass(cls):
    cls.current=v.read(v.CURRENT,200000,v.CURRENT_SHA)
    cls.expected=v.prospective_current_variant_delta(cls.current)
 def test_exact_minimal_prospective_delta(self):
    r=v.validate_candidate(self.current,self.expected)
    self.assertTrue(r['all_other_bytes_preserved'])
    self.assertFalse(r['actual_native_or_visual_qualification'])
 def test_historical_snapshot_candidate_refused(self):
    historical=v.read('/media/arthur/tmp/iris-control-r30-p13-reported-path-round-r1-20261227/candidate.yaml',200000,
                       'cecf24e44fa1be5f5e1215d12e2b88e8d3c6f0eec2acc373eb238b6a9a938675')
    with self.assertRaisesRegex(ValueError,'more than'):v.validate_candidate(self.current,historical)
 def test_changed_canonical_revision_refused_even_if_otherwise_valid(self):
    with self.assertRaisesRegex(ValueError,'drift'):v.validate_candidate(self.current+b'\n',self.expected+b'\n')
 def test_mutated_current_owner_nodes_refused(self):
    s=self.expected.decode();a,b=v.selected_round_span(s);roundblock=s[a:b]
    n0,n1=v.selected_node_span(roundblock,'n8')
    n8=roundblock[n0:n1];self.assertIn('kind: "key_value"',n8)
    x=(s[:a+n0]+n8.replace('kind: "key_value"','kind: "container"',1)+s[a+n1:]).encode()
    with self.assertRaisesRegex(ValueError,'more than'):v.validate_candidate(self.current,x)
 def test_mutated_guard_and_provenance_refused(self):
    s=self.expected.decode();a,b=v.selected_round_span(s);roundblock=s[a:b]
    for old,new in [('Reported: ','Selected: '),('!(screen.start_changed ?? false)','true')]:
      self.assertIn(old,roundblock)
      x=(s[:a]+roundblock.replace(old,new,1)+s[b:]).encode()
      with self.assertRaisesRegex(ValueError,'more than'):v.validate_candidate(self.current,x)
 def test_no_changes_or_pad_experiment_not_accepted(self):
    with self.assertRaisesRegex(ValueError,'more than'):v.validate_candidate(self.current,self.current)
    s=self.expected.decode();a,b=v.selected_round_span(s);section=s[a:b]
    n0,n1=v.selected_node_span(section,'n6');n6=section[n0:n1];self.assertIn('padding: 8',n6)
    x=(s[:a+n0]+n6.replace('padding: 8','padding: 4',1)+s[a+n1:]).encode()
    with self.assertRaisesRegex(ValueError,'more than'):v.validate_candidate(self.current,x)
if __name__=='__main__':unittest.main(verbosity=2)
