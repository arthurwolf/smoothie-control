"""Optional primary citations never relax runtime resource constraints."""
import hashlib
import inspect
import offline_citations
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
 def primary_declarations(self,catalog,docs_root,evidence):
  self.assertIn('primary_evidence',inspect.signature(local_primary_citations).parameters,'Explicit primary evidence declaration API is missing')
  return local_primary_citations(catalog,docs_root,primary_evidence=evidence)
 def test_prusa_documentary_task_evidence_declares_retained_html(self):
  tasks=json.loads((ROOT/'tasks.json').read_text())
  evidence=[row for task in tasks['tasks'] for row in task.get('evidence',[])]
  declared=self.primary_declarations(json.loads((ROOT/'source-catalog.json').read_text()),ROOT.parent,evidence)
  ref='research/panel-research/sources/fdm-prusa-mk3s-lcd-fw3-x/experimental-menu-mk3-s-_161213.html'
  self.assertTrue(is_local_primary_citation('a','href',ref,declared,ROOT.parent))
 def test_explicit_primary_evidence_accepts_known_local_path_bases(self):
  for local in ['sources/panel/manual.txt',self.ref,'docs/'+self.ref]:
   with self.subTest(local=local):
    evidence=[{'source_id':'manual','locator':'section 1','local':local}]
    declared=self.primary_declarations({},self.docs,evidence)
    self.assertEqual(declared,{self.ref})
    self.assertTrue(is_local_primary_citation('a','href',self.ref+'#section-1',declared,self.docs))
    for tag,key in [('script','src'),('img','src'),('link','href')]:
     self.assertFalse(is_local_primary_citation(tag,key,self.ref,declared,self.docs))
 def test_primary_evidence_requires_explicit_source_and_locator(self):
  for row in [{'local':'docs/'+self.ref}, {'source_id':'','locator':'p1','local':'docs/'+self.ref}, {'source_id':'manual','local':'docs/'+self.ref}, {'source_id':'manual','locator':' ','local':'docs/'+self.ref}, {'local':{'source_id':'manual','locator':'p1','local':'docs/'+self.ref}}]:
   with self.subTest(row=row):self.assertEqual(self.primary_declarations({},self.docs,[row]),set())
 def test_primary_evidence_cannot_bypass_containment_or_existence(self):
  refs=['docs/'+self.ref.replace('/panel/manual.txt','/panel/../panel/manual.txt'),'docs/'+self.ref.replace('/panel/manual.txt','/panel/%2e%2e/panel/manual.txt'),str(self.source),'https://unknown.test/'+self.ref,'docs/'+self.ref.replace('manual.txt','missing.txt'),'docs/'+self.ref.replace('/','\\')]
  for local in refs:
   with self.subTest(local=local):self.assertEqual(self.primary_declarations({},self.docs,[{'source_id':'manual','locator':'p1','local':local}]),set())
  outside=self.docs/'outside-primary.txt';outside.write_text('outside');self.source.unlink();self.source.symlink_to(outside)
  self.assertEqual(self.primary_declarations({},self.docs,[{'source_id':'manual','locator':'p1','local':'docs/'+self.ref}]),set())


class OriginalImageCitationsTest(unittest.TestCase):
    def setUp(self):
        scratch='/media/arthur/tmp/smoothie-shared-screens-20261019/objective-reconciliation-20261023/score-completion-route/documentary-demand-hold'
        temporary=tempfile.TemporaryDirectory(dir=scratch,prefix='original-image-test-')
        self.addCleanup(temporary.cleanup)
        self.docs=Path(temporary.name)
        self.ref='research/panel-research/assets/panel/image.png'
        self.canonical_ref='panel-task-research/images/canonical.png'
        self.original=self.docs/self.ref; self.original.parent.mkdir(parents=True)
        self.canonical=self.docs/self.canonical_ref; self.canonical.parent.mkdir(parents=True)
        self.content=b'Synthetic byte-comparison fixture; not image evidence'
        self.original.write_bytes(self.content); self.canonical.write_bytes(self.content)
        self.catalog={'screens':[{'image':{'original_src':'assets/panel/image.png','src':self.canonical_ref}}]}
        self.manifest={'images/canonical.png':{'sha256':hashlib.sha256(self.content).hexdigest(),'bytes':len(self.content)}}

    def bindings(self,catalog=None,manifest=None,**options):
        function=getattr(offline_citations,'local_original_image_bindings',None)
        self.assertTrue(callable(function),'Source-bound original-image API is missing')
        return function(self.catalog if catalog is None else catalog,self.manifest if manifest is None else manifest,self.docs,**options)

    def allowed(self,tag,key,ref,bindings):
        function=getattr(offline_citations,'is_local_original_image',None)
        self.assertTrue(callable(function),'Source-bound image resource gate is missing')
        return function(tag,key,ref,bindings,self.docs)

    def test_only_declared_manifest_bound_identical_images_qualify(self):
        bindings=self.bindings()
        self.assertEqual(set(bindings),{self.ref})
        for tag,key in [('img','src'),('a','href')]:
            self.assertTrue(self.allowed(tag,key,self.ref+'?edition=1#figure',bindings))
        for tag,key in [('script','src'),('link','href'),('video','poster'),('iframe','src'),('a','src')]:
            self.assertFalse(self.allowed(tag,key,self.ref,bindings))
        other=self.original.with_name('other.png');other.write_bytes(self.content)
        self.assertFalse(self.allowed('img','src',self.ref.replace('image.png','other.png'),bindings))

    def test_unrelated_or_missing_image_declarations_do_not_qualify(self):
        for catalog in [{'image':self.catalog['screens'][0]['image']},{'screens':[{'local':self.ref}]},{'screens':[{'image':{'original_src':'assets/panel/image.png'}}]}]:
            self.assertEqual(self.bindings(catalog=catalog),{})
        self.original.unlink();self.assertEqual(self.bindings(),{})

    def test_manifest_and_both_image_bytes_are_required(self):
        self.assertEqual(self.bindings(manifest={}),{})
        self.assertEqual(self.bindings(manifest={'images/canonical.png':{'sha256':'0'*64,'bytes':len(self.content)}}),{})
        self.assertEqual(self.bindings(manifest={'images/canonical.png':{'sha256':hashlib.sha256(self.content).hexdigest(),'bytes':1}}),{})
        self.original.write_bytes(b'changed original');self.assertEqual(self.bindings(),{})
        self.original.write_bytes(self.content);self.canonical.write_bytes(b'changed canonical');self.assertEqual(self.bindings(),{})

    def test_declaration_and_resource_paths_cannot_escape(self):
        for original in ['assets/panel/../panel/image.png','assets/panel/%2e%2e/panel/image.png','/'+self.ref,'https://unknown.test/'+self.ref,'assets/panel\\image.png']:
            with self.subTest(original=original):
                catalog={'screens':[{'image':{'original_src':original,'src':self.canonical_ref}}]}
                self.assertEqual(self.bindings(catalog=catalog),{})
        for canonical in ['panel-task-research/images/../images/canonical.png','panel-task-research/images/%2e%2e/images/canonical.png','/'+self.canonical_ref,'https://unknown.test/'+self.canonical_ref,'panel-task-research/images\\canonical.png']:
            with self.subTest(canonical=canonical):
                catalog={'screens':[{'image':{'original_src':'assets/panel/image.png','src':canonical}}]}
                self.assertEqual(self.bindings(catalog=catalog),{})
        bindings=self.bindings()
        for ref in ['/'+self.ref,self.ref.replace('/panel/image.png','/panel/../panel/image.png'),self.ref.replace('/panel/image.png','/panel/%2e%2e/panel/image.png'),'https://unknown.test/'+self.ref]:
            self.assertFalse(self.allowed('img','src',ref,bindings))

    def test_original_and_canonical_symlink_escape_rejected(self):
        outside=self.docs/'outside.png';outside.write_bytes(self.content)
        for target in [self.original,self.canonical]:
            with self.subTest(target=target):
                target.unlink();target.symlink_to(outside)
                self.assertEqual(self.bindings(),{})
                target.unlink();target.write_bytes(self.content)

    def test_requested_reference_filter_is_exact(self):
        self.assertEqual(self.bindings(references=['research/panel-research/assets/other.png']),{})
        self.assertEqual(set(self.bindings(references=[self.ref+'#figure'])),{self.ref})

    def test_binding_rechecked_after_declaration(self):
        bindings=self.bindings()
        self.original.write_bytes(b'changed');self.assertFalse(self.allowed('img','src',self.ref,bindings))
        self.original.write_bytes(self.content);self.canonical.write_bytes(b'changed');self.assertFalse(self.allowed('a','href',self.ref,bindings))

if __name__=='__main__':unittest.main()
