"""Descriptive annotations must fail closed without changing research decisions."""
import copy
import hashlib
import json
from pathlib import Path
import unittest

from descriptive_annotations import validate_annotations

FOLDER = Path(__file__).resolve().parent

def digest(value):
    return hashlib.sha256(json.dumps(value, sort_keys=True, ensure_ascii=False,
        separators=(',', ':'), allow_nan=False).encode()).hexdigest()

class DescriptiveAnnotationsTests(unittest.TestCase):
    def setUp(self):
        self.body = b'version-bound source bytes'
        self.definition = {'id': 'navigation', 'title': 'Navigation é', 'definition': 'Select areas.'}
        self.screen = {'interface_id': 'control', 'screen_id': 'surface', 'category_id': 'overview',
            'type_id': 'navigation', 'entity_kind': 'screen-state', 'purpose_status': 'resolved'}
        self.catalog = {'categories': [{'id': 'overview', 'types': [self.definition]}], 'screens': [self.screen]}
        self.record = {'interface_id': 'control', 'screen_id': 'surface',
            'catalog_record_sha256': digest(self.screen),
            'baseline_pair': {'category_id': 'overview', 'type_id': 'navigation'},
            'representation': {'kind': 'mode_dependent_surface', 'co_presence': 'conditional',
                'conditions': ['Different controls in different modes.']},
            'sources': [{'id': 'S1', 'path': 'manual/source.pdf',
                'sha256': hashlib.sha256(self.body).hexdigest(), 'version': 'Edition 1', 'locator': 'PDF 2'}],
            'claims': [{'id': 'files', 'text': 'Opens file management.', 'relation': 'destination',
                'source_ids': ['S1'], 'scope': 'Current mode only',
                'type_hint': {'category_id': 'overview', 'type_id': 'navigation'},
                'type_definition_sha256': digest(self.definition)}],
            'remaining_questions': ['Installed variant unknown.']}
        self.document = {'version': 1, 'scope': 'descriptive_only_not_classification_or_demand',
            'records': [self.record]}

    def validate(self, document=None, loader=None):
        return validate_annotations(self.document if document is None else document,
            self.catalog, loader or (lambda path: self.body))

    def assert_invalid(self, document=None, loader=None):
        result = self.validate(document, loader)
        self.assertEqual('invalid', result['status'])
        self.assertEqual([], result['records'])
        self.assertTrue(result['errors'])

    def test_destination_claim_remains_description_without_classification_or_input_mutation(self):
        before = copy.deepcopy((self.document, self.catalog))
        result = self.validate()
        self.assertEqual('valid', result['status'])
        self.assertEqual([self.record], result['records'])
        self.assertEqual(before, (self.document, self.catalog))
        result['records'][0]['claims'][0]['text'] = 'Changed copy'
        self.assertEqual('Opens file management.', self.record['claims'][0]['text'])
        self.assertEqual('resolved', self.screen['purpose_status'])

    def test_stale_source_or_unavailable_loader_rejects_all_records(self):
        self.assert_invalid(loader=lambda path: b'changed bytes')
        def unavailable(path):
            raise OSError('missing file')
        self.assert_invalid(loader=unavailable)
        self.assert_invalid(loader=lambda path: 'not bytes')

    def test_stale_catalog_or_definition_cannot_replay_annotation(self):
        self.screen['title'] = 'New meaning'
        self.assert_invalid()
        self.record['catalog_record_sha256'] = digest(self.screen)
        self.definition['definition'] = 'Changed scope'
        self.assert_invalid()

    def test_unknown_identity_type_and_mismatched_baseline_fail_closed(self):
        mutations = [lambda r: r.update(screen_id='missing'),
            lambda r: r['baseline_pair'].update(type_id='missing'),
            lambda r: r['claims'][0]['type_hint'].update(type_id='missing')]
        for mutate in mutations:
            with self.subTest(mutate=mutate):
                doc = copy.deepcopy(self.document); mutate(doc['records'][0]); self.assert_invalid(doc)

    def test_duplicate_records_sources_claims_and_source_refs_are_rejected(self):
        for field in ('records', 'sources', 'claims', 'source_ids'):
            with self.subTest(field=field):
                doc = copy.deepcopy(self.document); r = doc['records'][0]
                array = doc['records'] if field == 'records' else r['claims'][0]['source_ids'] if field == 'source_ids' else r[field]
                array.append(copy.deepcopy(array[0])); self.assert_invalid(doc)

    def test_source_alias_does_not_duplicate_one_document_under_two_ids(self):
        alias = {**self.record['sources'][0], 'id': 'S2'}
        self.record['sources'].append(alias)
        self.assert_invalid()

    def test_malformed_or_duplicate_taxonomy_inventory_fails_closed(self):
        original = copy.deepcopy(self.catalog)
        for categories in ([{'id': 'overview', 'types': {}}],
                           [{'id': 'overview', 'types': [self.definition, self.definition]}],
                           original['categories'] * 2,
                           [{'id': [], 'types': []}]):
            with self.subTest(categories=categories):
                self.catalog = {**copy.deepcopy(original), 'categories': categories}
                self.assert_invalid()
                self.assert_invalid({**self.document, 'records': []})
        self.catalog = original

    def test_unbound_claim_source_and_missing_type_digest_rejected(self):
        for key in ('source_ids', 'type_definition_sha256'):
            doc = copy.deepcopy(self.document)
            if key == 'source_ids': doc['records'][0]['claims'][0][key] = ['missing']
            else: del doc['records'][0]['claims'][0][key]
            self.assert_invalid(doc)

    def test_invalid_shapes_nonstring_numbers_bool_and_nan_report_errors(self):
        for field, value in [('claims', {}), ('sources', None), ('remaining_questions', [False]),
                             ('interface_id', 7), ('remaining_questions', [float('nan')])]:
            with self.subTest(field=field, value=value):
                doc = copy.deepcopy(self.document); doc['records'][0][field] = value; self.assert_invalid(doc)
        for doc in (None, [], {'version': True, 'scope': self.document['scope'], 'records': []}):
            self.assert_invalid(doc if doc is not None else {'version': None})

    def test_absolute_traversal_and_nonlocal_source_paths_never_reach_loader(self):
        for path in ('/etc/passwd', '../manual.pdf', 'manual/../source.pdf', 'C:\\source.pdf',
                     'https://example.org/a', 'manual//source.pdf', './manual.pdf'):
            doc = copy.deepcopy(self.document);doc['records'][0]['sources'][0]['path'] = path
            calls=[];self.assert_invalid(doc, lambda path: calls.append(path) or self.body)
            self.assertEqual([], calls)

    def test_strict_keys_reject_demand_ranking_status_and_type_overrides(self):
        for container, key, value in [('top','probability',.5),('record','purpose_status','resolved'),
            ('representation','rank',1),('claim','visits',0),('source','category_id','overview')]:
            doc=copy.deepcopy(self.document);r=doc['records'][0]
            target={'top':doc,'record':r,'representation':r['representation'],
                'claim':r['claims'][0],'source':r['sources'][0]}[container]
            target[key]=value;self.assert_invalid(doc)

    def test_unknown_empty_claims_are_valid_without_zero_or_fabricated_functions(self):
        self.record['claims']=[];self.record['sources']=[]
        self.record['representation']={'kind':'unknown','co_presence':'unknown','conditions':[]}
        result=self.validate();self.assertEqual('valid',result['status'])
        self.assertEqual([],result['records'][0]['claims'])
        self.assertNotIn('visits',result['records'][0])

    def test_one_bad_record_yields_no_partially_accepted_registry(self):
        self.document['records'].append({**copy.deepcopy(self.record),'screen_id':'unknown'})
        self.assert_invalid()

    def test_null_type_hint_needs_no_definition_and_rejects_unowned_digest(self):
        self.record['claims'][0]['type_hint']=None
        del self.record['claims'][0]['type_definition_sha256']
        self.assertEqual('valid',self.validate()['status'])
        self.record['claims'][0]['type_definition_sha256']='0'*64
        self.assert_invalid()

    def test_real_registry_is_valid_and_preserves_all_records_and_catalog(self):
        catalog=json.loads((FOLDER/'catalog.json').read_text())
        doc=json.loads((FOLDER/'descriptive-annotations-v1.json').read_text())
        before=copy.deepcopy(catalog)
        project=FOLDER.parent.parent
        result=validate_annotations(doc,catalog,lambda path:(project/path).read_bytes())
        self.assertEqual([],result['errors'])
        self.assertEqual('valid',result['status'])
        self.assertEqual(doc['records'],result['records'])
        self.assertEqual(catalog,before)
        tnc=[r for r in result['records'] if r['interface_id']=='cnc-heidenhain-tnc640']
        self.assertEqual(['touch-panel'],[r['screen_id'] for r in tnc])

if __name__ == '__main__':
    unittest.main()
