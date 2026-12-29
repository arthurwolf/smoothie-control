"""Regression cases for the comparison ledger, with no writes to the actual gallery."""
import unittest
from unittest.mock import patch
from PIL import Image
from audit import changed_pixels, revision_links
from pathlib import Path
from refresh_comparisons import prepare, validate_revisions


def row(name, **changes):
    return dict({'id':name, 'kind':'panel', 'route':'demo.yaml'}, **changes)


def synthetic_pair(record):
    """Use a distinct background pixel and the same changed region for duplicate tests."""
    image = Image.new('RGB', (12, 12))
    image.putpixel((0, 0), (record.get('background', 0), 0, 0))
    before = image.copy()
    image.putpixel((6, 6), (0, record.get('amount', 50), 0))
    return (before.tobytes(), image.tobytes()), changed_pixels(before, image)


@patch('refresh_comparisons.image_pair', synthetic_pair)
class RevisionTests(unittest.TestCase):
    def test_links_keep_immediate_successor_for_each_reviewer_anchor(self):
        first = row('first')
        middle = row('middle', supersedes='first')
        last = row('last', supersedes='middle')
        self.assertEqual(revision_links([last], [middle, first]), {'first': middle, 'middle': last})

    def test_closed_history_loop_cannot_hide_behind_a_current_comparison(self):
        with self.assertRaisesRegex(ValueError, 'Unreachable'):
            revision_links([row('live')], [row('a', supersedes='b'), row('b', supersedes='a')])

    def test_same_id_cannot_be_both_historical_and_current(self):
        with self.assertRaisesRegex(ValueError, 'Duplicate'):
            revision_links([row('same')], [row('same')])

    def test_revision_chain(self):
        validate_revisions([row('c',supersedes='b'), row('d',amount=70)],
                           [row('a'), row('b',supersedes='a')])

    def test_repeated_change_on_another_background(self):
        with self.assertRaisesRegex(ValueError, 'Repeated'):
            validate_revisions([row('a'), row('b',background=200)], [])

    def test_orphan(self):
        with self.assertRaisesRegex(ValueError, 'Unreachable'):
            validate_revisions([row('a')], [row('old')])

    def test_cycle(self):
        with self.assertRaisesRegex(ValueError, 'Broken'):
            validate_revisions([row('c',supersedes='b')], [row('b',supersedes='b')])

    def test_missing_revision(self):
        with self.assertRaisesRegex(ValueError, 'Broken'):
            validate_revisions([row('c',supersedes='b')], [])

    def test_wrong_destination(self):
        with self.assertRaisesRegex(ValueError, 'route or kind'):
            validate_revisions([row('b',supersedes='a')], [row('a',route='other.yaml')])

    def test_shared_predecessor(self):
        with self.assertRaisesRegex(ValueError, 'shared'):
            validate_revisions([row('b',supersedes='a'), row('c',amount=10,supersedes='a')], [row('a')])


class StagingTests(unittest.TestCase):
    def test_bad_second_image_does_not_publish_first(self):
        baseline = {'demo.yaml': 'original'}
        spec = dict(before_source='original', after_source='current',
                    before_image='first', after_image='second', benefit='Visible', check='Checked')
        with patch('refresh_comparisons.digest', side_effect=['current', 'first', 'unexpected']), \
                patch('refresh_comparisons.GALLERY') as gallery:
            with self.assertRaisesRegex(ValueError, 'changed since inspection'):
                prepare(row('map', before_source='original'), spec, baseline, Path('captures'))
            self.assertEqual(gallery.mock_calls, [])

    def test_staged_changes_are_compared_with_published_images(self):
        active = row('active')
        candidate = row('candidate')
        directory = Path('captures')
        with patch('refresh_comparisons.image_pair', return_value=(('a','b'), 'delta')) as inspect:
            with self.assertRaisesRegex(ValueError, 'Repeated'):
                validate_revisions([active, candidate], [], {'candidate': directory})
            inspect.assert_any_call(active)
            inspect.assert_any_call(candidate, directory)


if __name__ == '__main__':
    unittest.main()
