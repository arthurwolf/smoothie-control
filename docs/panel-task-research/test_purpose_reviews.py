"""Effective purpose decisions must never silently erase retained review claims."""
import copy
import hashlib
import json
import tempfile
import unittest
from pathlib import Path


def digest(value):
    return hashlib.sha256(json.dumps(value, sort_keys=True, separators=(',', ':'), ensure_ascii=False).encode()).hexdigest()


class PurposeReviewsTest(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory(dir='/media/arthur/tmp/smoothie-shared-screens-20261019')
        self.addCleanup(self.temp.cleanup)
        self.root = Path(self.temp.name)
        self.folder = self.root / 'docs' / 'panel-task-research'
        self.folder.mkdir(parents=True)
        self.type = {'id': 'composition', 'title': 'Composition', 'definition': 'Edit selected patterns.'}
        self.baseline = {'interface_id': 'machine', 'screen_id': 'edit', 'type_id': 'old', 'category_id': 'programs'}
        self.screen = dict(self.baseline, type_id='composition')
        self.catalog = {'screens': [self.screen], 'categories': [{'id': 'programs', 'types': [self.type]}]}
        self.source = {'screens': [self.baseline]}
        self.review = {'interface_id': 'machine', 'screen_id': 'edit', 'current_type_id': 'old', 'verdict': 'uncertain', 'reason': 'Machining-specific definition.'}
        self.groups = [{'group': 'first', 'reviewed': [self.review]}]
        self.artifact = {'source_sha256': 'a' * 64, 'states': [{'state_id': 'edit', 'pdf_pages_1based': [76, 77]}]}
        self.artifact_path = self.folder / 'evidence.json'
        self.artifact_path.write_text(json.dumps(self.artifact))
        self.resolution = {
            'id': 'composition-purpose', 'status': 'accepted', 'review_scope':'screen_purpose', 'interface_id': 'machine', 'screen_id': 'edit',
            'baseline_type_id': 'old', 'baseline_screen_sha256': digest(self.baseline),
            'effective_type_id': 'composition', 'effective_category_id': 'programs',
            'type_definition_sha256': digest(self.type),
            'supersedes': [{'group': 'first', 'review_scope':'screen_purpose', 'row_sha256': digest(self.review), 'type_at_review': 'old'}],
            'source': {'artifact_path': 'docs/panel-task-research/evidence.json',
                       'artifact_sha256': hashlib.sha256(self.artifact_path.read_bytes()).hexdigest(),
                       'pdf_sha256': 'a' * 64, 'pdf_pages': [76, 77]},
            'reason': 'Documented composition actions fit this explicit definition.'}

    def evaluate(self, resolutions=None):
        from purpose_reviews import evaluate_purpose_reviews
        return evaluate_purpose_reviews(self.folder, self.catalog, self.source, self.groups,
            {'schema_version': 1, 'resolutions': [self.resolution] if resolutions is None else resolutions})

    def row(self, result):
        return result['screens'][('machine', 'edit')]

    def source_code_fixture(self):
        path = self.root / 'menu.cpp'
        path.write_text('first\nsecond\nthird\n')
        entry = {'path': 'menu.cpp', 'sha256': hashlib.sha256(path.read_bytes()).hexdigest(),
                 'line_ranges': [[1, 2]]}
        self.artifact = {'source_identity': {'dataset': 'data/machine.json'},
                         'records': [{'screen_id': 'edit', 'evidence': [copy.deepcopy(entry)]}]}
        self.resolution['source'] = {'evidence_kind': 'source_code',
            'artifact_path': 'docs/panel-task-research/evidence.json', 'files': [entry]}
        self.refresh_artifact()

    def refresh_artifact(self):
        self.artifact_path.write_text(json.dumps(self.artifact))
        self.resolution['source']['artifact_sha256'] = hashlib.sha256(self.artifact_path.read_bytes()).hexdigest()

    def test_source_code_exact_state_file_and_ranges_resolve(self):
        self.source_code_fixture()
        self.assertEqual(self.row(self.evaluate())['status'], 'resolved')
        self.artifact['source_identity'] = {'interface_id': 'machine'}
        self.refresh_artifact()
        self.assertEqual(self.row(self.evaluate())['status'], 'resolved')

    def test_source_code_invalid_bindings_preserve_uncertainty(self):
        for field, value in [('path', '../menu.cpp'), ('path', '/menu.cpp'),
                             ('path', 'missing.cpp'), ('sha256', '0' * 64),
                             ('line_ranges', []), ('line_ranges', [[True, 2]]),
                             ('line_ranges', [[0, 2]]), ('line_ranges', [[2, 1]]),
                             ('line_ranges', [[1, 4]]), ('line_ranges', [[1, 1]])]:
            self.source_code_fixture()
            self.resolution['source']['files'][0][field] = value
            with self.subTest(field=field, value=value):
                result = self.evaluate()
                self.assertTrue(result['errors'])
                self.assertEqual(self.row(result)['status'], 'uncertain')
        for mutation in ['screen', 'interface', 'missing', 'stale', 'duplicate', 'kind', 'binary']:
            self.source_code_fixture()
            if mutation == 'screen': self.artifact['records'][0]['screen_id'] = 'other'
            if mutation == 'interface': self.artifact['source_identity']['dataset'] = 'other.json'
            if mutation == 'missing': self.artifact['records'][0]['evidence'] = []
            if mutation == 'stale': (self.root / 'menu.cpp').write_text('changed\n')
            if mutation == 'duplicate': self.resolution['source']['files'] *= 2
            if mutation == 'kind': self.resolution['source']['evidence_kind'] = 'unknown'
            if mutation == 'binary': (self.root / 'menu.cpp').write_bytes(b'\xff')
            self.refresh_artifact()
            with self.subTest(mutation=mutation):
                result = self.evaluate()
                self.assertTrue(result['errors'])
                self.assertEqual(self.row(result)['status'], 'uncertain')

    def test_source_code_malformed_shapes_and_symlink_escape_fail_closed(self):
        for value in [None, {}, [], [None], [{'path': []}],
                      [{'path': 'menu.cpp', 'line_ranges': '1-2'}]]:
            self.source_code_fixture()
            self.resolution['source']['files'] = value
            with self.subTest(files=value):
                result = self.evaluate()
                self.assertTrue(result['errors'])
                self.assertEqual(self.row(result)['validated_resolutions'], [])
        self.source_code_fixture()
        (self.root / 'outside-link').symlink_to(self.root.parent)
        self.resolution['source']['files'][0]['path'] = 'outside-link/menu.cpp'
        self.assertTrue(self.evaluate()['errors'])

    def test_explicit_pdf_kind_preserves_existing_contract(self):
        self.resolution['source']['evidence_kind'] = 'pdf'
        self.assertEqual(self.row(self.evaluate())['status'], 'resolved')

    def test_explicit_valid_claim_clears_only_purpose_uncertainty(self):
        before = copy.deepcopy(self.groups)
        row = self.row(self.evaluate())
        self.assertEqual(row['status'], 'resolved')
        self.assertEqual(row['active_uncertainty_reasons'], [])
        self.assertEqual(row['validated_resolutions'], ['composition-purpose'])
        self.assertEqual(self.groups, before)
        self.assertNotIn('visual_acceptance', row)

    def test_resolution_and_predecessor_scope_must_be_explicit_purpose(self):
        for location in ['resolution', 'predecessor']:
            for value in [None, 'visual_acceptance', '*']:
                candidate=copy.deepcopy(self.resolution)
                target=candidate if location=='resolution' else candidate['supersedes'][0]
                target['review_scope']=value
                result=self.evaluate([candidate])
                self.assertTrue(result['errors'])
                self.assertEqual(self.row(result)['status'],'uncertain')
                self.assertEqual(self.row(result)['validated_resolutions'],[])

    def test_each_binding_failure_retains_uncertainty(self):
        cases = [('interface_id', 'another'), ('screen_id', 'other'), ('baseline_type_id', 'wrong'),
                 ('baseline_screen_sha256', '0' * 64), ('effective_type_id', 'wrong'),
                 ('effective_category_id', 'wrong'), ('type_definition_sha256', '0' * 64), ('status', 'proposed')]
        for key, value in cases:
            with self.subTest(key=key):
                resolution = copy.deepcopy(self.resolution); resolution[key] = value
                result = self.evaluate([resolution])
                self.assertTrue(result['errors'])
                self.assertNotEqual(self.row(result)['status'], 'resolved')
                self.assertEqual(len(self.row(result)['active_uncertainty_reasons']), 1)

    def test_bad_reference_and_source_never_suppress_history(self):
        variants = []
        for field, value in [('group', 'other'), ('row_sha256', '0' * 64), ('type_at_review', 'wrong')]:
            row = copy.deepcopy(self.resolution); row['supersedes'][0][field] = value; variants.append(row)
        for field, value in [('artifact_path', '../escape.json'), ('artifact_sha256', '0' * 64), ('pdf_sha256', 'b' * 64), ('pdf_pages', []), ('pdf_pages', [78]), ('pdf_pages', [True])]:
            row = copy.deepcopy(self.resolution); row['source'][field] = value; variants.append(row)
        row = copy.deepcopy(self.resolution); row['supersedes'] = []; variants.append(row)
        for resolution in variants:
            with self.subTest(resolution=resolution):
                result = self.evaluate([resolution])
                self.assertTrue(result['errors'])
                self.assertEqual(self.row(result)['validated_resolutions'], [])
                self.assertEqual(len(self.row(result)['active_uncertainty_reasons']), 1)

    def test_remaining_claim_blocks_resolution_independent_of_order(self):
        self.groups.append({'group': 'second', 'reviewed': [dict(self.review, reason='Mixed preparation purpose.')]})
        first = self.row(self.evaluate())
        self.groups.reverse()
        second = self.row(self.evaluate())
        self.assertEqual(first, second)
        self.assertEqual(first['status'], 'uncertain')
        self.assertEqual(first['active_uncertainty_reasons'], ['Mixed preparation purpose.'])

    def test_exact_replay_is_idempotent_but_conflicting_id_is_rejected(self):
        self.assertEqual(self.evaluate(), self.evaluate([self.resolution, copy.deepcopy(self.resolution)]))
        other = dict(copy.deepcopy(self.resolution), reason='A different accepted payload.')
        result = self.evaluate([self.resolution, other])
        self.assertTrue(result['errors'])
        self.assertEqual(self.row(result)['validated_resolutions'], [])

    def test_duplicate_claim_owners_are_rejected(self):
        for other in [dict(copy.deepcopy(self.resolution), id='other')]:
            result = self.evaluate([self.resolution, other])
            self.assertTrue(result['errors'])
            self.assertEqual(self.row(result)['validated_resolutions'], [])

    def test_malformed_external_shapes_report_errors_instead_of_crashing(self):
        for field in ['interface_id', 'screen_id', 'id', 'effective_type_id', 'effective_category_id']:
            for value in [[], {}, None]:
                row = copy.deepcopy(self.resolution); row[field] = value
                with self.subTest(field=field, value=value):
                    result = self.evaluate([row])
                    self.assertTrue(result['errors'])
                    self.assertNotEqual(self.row(result)['status'], 'resolved')

    def test_retain_history_cannot_be_erased_by_uncertainty_resolution(self):
        self.review['verdict'] = 'retain'
        self.resolution['supersedes'][0]['row_sha256'] = digest(self.review)
        self.assertTrue(self.evaluate()['errors'])

    def test_self_or_resolution_cycles_are_invalid(self):
        first = dict(copy.deepcopy(self.resolution), supersedes_resolution_ids=['composition-purpose'])
        second = dict(copy.deepcopy(self.resolution), id='other', supersedes_resolution_ids=['composition-purpose'])
        for rows in [[first], [dict(copy.deepcopy(self.resolution), supersedes_resolution_ids=['other']), second]]:
            result = self.evaluate(rows)
            self.assertTrue(result['errors'])
            self.assertEqual(self.row(result)['validated_resolutions'], [])

    def test_baseline_and_historical_intermediate_type_can_differ(self):
        self.review['current_type_id'] = 'intermediate'
        self.resolution['supersedes'][0].update(row_sha256=digest(self.review), type_at_review='intermediate')
        self.assertEqual(self.row(self.evaluate())['status'], 'resolved')

    def test_physical_reference_keeps_history_but_has_no_screen_purpose(self):
        self.screen['entity_kind'] = 'physical-reference'
        result = self.row(self.evaluate([]))
        self.assertEqual(result['status'], 'not-applicable')
        self.assertEqual(result['historical_uncertainty_reasons'], ['Machining-specific definition.'])
        self.assertEqual(result['active_uncertainty_reasons'], [])

    def test_absent_resolution_preserves_uncertainty(self):
        row = self.row(self.evaluate([]))
        self.assertEqual(row['status'], 'uncertain')
        self.assertEqual(row['active_uncertainty_reasons'], ['Machining-specific definition.'])

    def test_coverage_consumes_resolution_without_promoting_visual_acceptance(self):
        from classification_coverage import generate
        files = {'catalog.json': self.catalog, 'source-catalog.json': self.source,
                 'taxonomy-review.json': self.groups, 'mapping.json': {'corrections': []},
                 'purpose-review-resolutions.json': {'schema_version': 1, 'resolutions': [self.resolution]}}
        for name, value in files.items():
            (self.folder / name).write_text(json.dumps(value))
        report = generate(self.folder)
        screen = report['screens'][0]
        self.assertEqual(screen['effective_purpose_review']['status'], 'resolved')
        self.assertEqual(screen['individual_review_records'][0]['verdict'], 'uncertain')
        self.assertEqual(screen['individual_review_records'][0]['type_at_review'], 'old')
        self.assertEqual(screen['visual_acceptance'], 'unverified')
        self.assertEqual(report['purpose_resolution_errors'], [])

    def test_different_supported_targets_do_not_become_last_record_wins(self):
        other = dict(copy.deepcopy(self.resolution), id='conflicting-target', effective_type_id='old')
        first = self.evaluate([self.resolution, other])
        second = self.evaluate([other, self.resolution])
        self.assertEqual(first, second)
        self.assertNotEqual(self.row(first)['status'], 'resolved')


class MarlinConfigurationAcceptanceTest(unittest.TestCase):
    def test_exact_configuration_purpose_preserves_other_acceptance_axes(self):
        from classification_coverage import generate
        report = generate(Path(__file__).resolve().parent)
        row = next(row for row in report['screens'] if row['interface_id'] ==
                   'fdm-marlin-reprapdiscount-fgsc-menu' and row['screen_id'] == 'configuration')
        self.assertEqual(report['purpose_resolution_errors'], [])
        self.assertEqual(row['effective_purpose_review']['status'], 'resolved')
        self.assertTrue(row['effective_purpose_review']['historical_uncertainty_reasons'])
        self.assertTrue(any(item['verdict'] == 'uncertain' for item in row['individual_review_records']))
        self.assertEqual(row['current_type_id'], 'machine-settings')
        self.assertEqual(row['entity_review_status'], 'legacy-unverified')
        self.assertEqual(row['visual_acceptance'], 'unverified')


class SourceDefinedPurposeAcceptanceTest(unittest.TestCase):
    def test_configure_and_info_resolve_only_purpose(self):
        from classification_coverage import generate
        report = generate(Path(__file__).resolve().parent)
        self.assertEqual(report['purpose_resolution_errors'], [])
        for interface_id, screen_id, type_id in [
            ('fdm-smoothieware-glcd-panel', 'configure_screen', 'machine-settings'),
            ('fdm-creality-ender3-v2-knob', 'main.info', 'identity'),
        ]:
            with self.subTest(interface=interface_id):
                row = next(row for row in report['screens'] if
                           row['interface_id'] == interface_id and row['screen_id'] == screen_id)
                self.assertEqual(row['effective_purpose_review']['status'], 'resolved')
                self.assertTrue(row['effective_purpose_review']['historical_uncertainty_reasons'])
                self.assertTrue(any(item['verdict'] == 'uncertain' for item in row['individual_review_records']))
                self.assertEqual(row['current_type_id'], type_id)
                self.assertEqual(row['entity_review_status'], 'legacy-unverified')
                self.assertEqual(row['visual_acceptance'], 'unverified')


class HaasFamilyPurposeAcceptanceTest(unittest.TestCase):
    def test_manual_family_purposes_do_not_accept_diagnostics_or_native_entities(self):
        from classification_coverage import generate
        report = generate(Path(__file__).resolve().parent)
        self.assertEqual(report['purpose_resolution_errors'], [])
        rows = {row['screen_id']: row for row in report['screens']
                if row['interface_id'] == 'cnc-haas-next-gen-control'}
        for screen_id, type_id in [('alarms', 'alarms'), ('settings', 'machine-settings')]:
            with self.subTest(screen=screen_id):
                row = rows[screen_id]
                review = row['effective_purpose_review']
                self.assertEqual(review['status'], 'resolved')
                self.assertTrue(review['historical_uncertainty_reasons'])
                self.assertEqual(review['active_uncertainty_reasons'], [])
                self.assertEqual(row['current_type_id'], type_id)
                self.assertEqual(row['entity_review_status'], 'legacy-unverified')
                self.assertEqual(row['visual_acceptance'], 'unverified')
        self.assertEqual(rows['diagnostics']['effective_purpose_review']['status'], 'uncertain')


class KlipperTuneFamilyPurposeAcceptanceTest(unittest.TestCase):
    def test_printing_parameter_family_keeps_offset_overlap_and_entity_limits(self):
        from classification_coverage import generate
        folder = Path(__file__).resolve().parent
        report = generate(folder)
        row = next(row for row in report['screens'] if row['interface_id'] ==
                   'fdm-klipper-lcd-menu-cfg' and row['screen_id'] == 'edit-main.tune')
        review = row['effective_purpose_review']
        self.assertEqual(report['purpose_resolution_errors'], [])
        self.assertEqual(review['status'], 'resolved')
        self.assertTrue(review['historical_uncertainty_reasons'])
        self.assertEqual(row['current_type_id'], 'process-settings')
        self.assertEqual(row['entity_review_status'], 'legacy-unverified')
        self.assertEqual(row['visual_acceptance'], 'unverified')
        resolutions = json.loads((folder / 'purpose-review-resolutions.json').read_text())
        resolution = next(item for item in resolutions['resolutions']
                          if item['id'] == 'klipper-tune-edit-organizing-purpose-20261024')
        self.assertTrue(any('overlaps calibration/leveling' in note
                            for note in resolution['feature_annotations']))


if __name__ == '__main__':
    unittest.main()
