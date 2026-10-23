"""Optional primary citations never relax runtime resource constraints."""
import json
import tempfile
import unittest
from pathlib import Path
from offline_citations import local_primary_citations, is_local_primary_citation
ROOT=Path(__file__).resolve().parent
class OfflinePrimaryCitationsTest(unittest.TestCase):
 def test_retained_paneldue_link_is_declared_and_existing(self):
  declared=local_primary_citations(json.loads((ROOT/'source-catalog.json').read_text()),ROOT.parent)
  self.assertTrue(is_local_primary_citation('a','href','research/panel-research/sources/fdm-duet-paneldue/UserInterface.cpp',declared,ROOT.parent))
 def setUp(self):
  self.temp=tempfile.TemporaryDirectory(dir='/media/arthur/tmp/smoothie-shared-screens-20261019/wazer-phase-participation',prefix='citation-test-');self.addCleanup(self.temp.cleanup);self.docs=Path(self.temp.name);self.source=self.docs/'research/panel-research/sources/panel/manual.txt';self.source.parent.mkdir(parents=True);self.source.write_text('primary');self.ref='research/panel-research/sources/panel/manual.txt';self.catalog={'screens':[{'evidence':[{'source_document':{'local':'sources/panel/manual.txt'}}]}]};self.declared=local_primary_citations(self.catalog,self.docs)
 def test_only_anchor_href_may_use_optional_source(self):
  for tag,key in [('img','src'),('script','src'),('link','href'),('video','poster'),('a','src')]:
   with self.subTest(tag=tag,key=key):self.assertFalse(is_local_primary_citation(tag,key,self.ref,self.declared,self.docs))
 def test_query_and_fragment_keep_same_declared_file(self):
  self.assertTrue(is_local_primary_citation('a','href',self.ref+'?edition=1#page=2',self.declared,self.docs))
 def test_undeclared_missing_external_absolute_and_traversal_rejected(self):
  other=self.source.with_name('other.txt');other.write_text('undeclared')
  for ref in [self.ref.replace('manual.txt','other.txt'),'/'+self.ref,'https://unknown.test/'+self.ref,'//unknown.test/'+self.ref,'research/panel-research/sources/panel/../panel/manual.txt','research/panel-research/sources/panel/%2e%2e/panel/manual.txt',self.ref.replace('/','\\')]:
   with self.subTest(ref=ref):self.assertFalse(is_local_primary_citation('a','href',ref,self.declared,self.docs))
  self.source.unlink();self.assertFalse(is_local_primary_citation('a','href',self.ref,self.declared,self.docs))
 def test_symlink_escape_rejected(self):
  outside=self.docs/'outside.txt';outside.write_text('outside');self.source.unlink();self.source.symlink_to(outside)
  self.assertFalse(is_local_primary_citation('a','href',self.ref,self.declared,self.docs));self.assertEqual(local_primary_citations(self.catalog,self.docs),set())
 def test_whole_source_root_symlink_escape_rejected(self):
  outside=self.docs/'outside-sources';outside.mkdir();(outside/'panel').mkdir();(outside/'panel/manual.txt').write_text('outside')
  self.source.unlink();self.source.parent.rmdir();source_root=self.docs/'research/panel-research/sources';source_root.rmdir();source_root.symlink_to(outside,target_is_directory=True)
  # Keep target inside the symlinked source root but outside the docs directory.
  separate_docs=self.docs/'isolated-docs';(separate_docs/'research/panel-research').mkdir(parents=True)
  (separate_docs/'research/panel-research/sources').symlink_to(outside,target_is_directory=True)
  self.assertEqual(local_primary_citations(self.catalog,separate_docs),set())
  self.assertFalse(is_local_primary_citation('a','href',self.ref,{self.ref},separate_docs))
 def test_only_source_document_local_provenance_is_used(self):
  for catalog in [{'local':'sources/panel/manual.txt'},{'source_document':{'local':'../sources/panel/manual.txt'}},{'source_document':{'local':str(self.source)}},{'source_document':{'local':'sources/panel/missing.txt'}}]:
   self.assertEqual(local_primary_citations(catalog,self.docs),set())
if __name__=='__main__':unittest.main()
