import pathlib,json,unittest
p=pathlib.Path(__file__).resolve().parent
class DictionaryTests(unittest.TestCase):
 def test_vocabulary(self):
  self.assertTrue((p/'dictionary-english.txt').exists(),'Expanded English dictionary has not been implemented')
  words=set((p/'dictionary-english.txt').read_text().splitlines())
  self.assertGreaterEqual(len(words),40000)
  for word in ['drive','driving','try','tried','tries','box','boxes','children','went']:self.assertIn(word,words)
  for word in ['tryed','boxs','childs','goed']:self.assertNotIn(word,words)
 def test_manifest_and_provenance(self):
  import hashlib
  m=json.loads((p/'dictionary-manifest.json').read_text())
  base=set((p/'dictionary-base.txt').read_text().splitlines())
  generated=set((p/'dictionary-generated.txt').read_text().splitlines())
  english=set((p/'dictionary-english.txt').read_text().splitlines())
  combined=set((p/'dictionary-all.txt').read_text().splitlines())
  self.assertFalse(base & generated)
  self.assertEqual(base|generated,english)
  self.assertEqual(len(base),m['base_words'])
  self.assertEqual(len(generated),m['additional_generated_words'])
  self.assertEqual(len(combined),m['editor_words'])
  origins=json.loads((p/'dictionary-origins.json').read_text())
  self.assertEqual(set(origins),generated)
  self.assertTrue(all(v['base'] in base for v in origins.values()))
  for name,digest in m['source_sha256'].items():self.assertEqual(hashlib.sha256((p/name).read_bytes()).hexdigest(),digest)
 def test_reference_hunspell(self):
  import ctypes,ctypes.util
  name=ctypes.util.find_library('hunspell-1.7')
  if not name:self.skipTest('libhunspell-1.7 unavailable')
  lib=ctypes.CDLL(name);lib.Hunspell_create.argtypes=[ctypes.c_char_p,ctypes.c_char_p];lib.Hunspell_create.restype=ctypes.c_void_p
  lib.Hunspell_spell.argtypes=[ctypes.c_void_p,ctypes.c_char_p];lib.Hunspell_destroy.argtypes=[ctypes.c_void_p]
  handle=lib.Hunspell_create(str(p/'dictionary-source.aff').encode(),str(p/'dictionary-source.dic').encode())
  self.assertTrue(handle)
  try:
   rejected=[word for word in (p/'dictionary-english.txt').read_text().splitlines() if not lib.Hunspell_spell(handle,word.encode())]
   self.assertEqual(rejected,[])
  finally:lib.Hunspell_destroy(handle)
if __name__=='__main__':unittest.main()
