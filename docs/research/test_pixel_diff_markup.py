"""Markup-only regression. The comparison callback is a labelled test fixture."""
import unittest

from pixel_diff import annotate_markup


STYLE = '<style>body{color:white}</style>'
SECTION = (
    '<section class="pair"><h3><span class="review-ref" data-review-ref="P277" '
    'id="ref-P277">P277</span> 360 × 360</h3>'
    '<figure><b>Before</b><button aria-label="Enlarge Shared jog panel · 360 × 360 · Before">'
    '<img width="360" height="360" src="shift-repairs/jog-motion-360-before.png" '
    'alt="Shared jog panel · 360 × 360 · Before"></button></figure>'
    '<figure><b>After</b><button aria-label="Enlarge Shared jog panel · 360 × 360 · After">'
    '<img width="360" height="360" src="shift-repairs/jog-motion-360-after.png" '
    'alt="Shared jog panel · 360 × 360 · After"></button></figure></section>'
)
DIV = (
    '<div class="pair"><figure><button aria-label="Before"><img src="before.png"></button>'
    '<figcaption>Before</figcaption></figure>'
    '<figure><button aria-label="After"><img src="after.png"></button>'
    '<figcaption>After</figcaption></figure></div>'
)
FIXTURE_LABEL = '<span class="pixel-rate">MARKUP TEST ONLY</span>'
FIXTURE_SVG = '<svg aria-hidden="true"><rect x="1" y="1" width="1" height="1"/></svg>'


class PixelDiffMarkupTest(unittest.TestCase):
    def setUp(self):
        self.pairs = []

    def comparison(self, before, after):
        self.pairs.append((before, after))
        return FIXTURE_LABEL, FIXTURE_SVG

    def test_actual_shift_repair_section_structure(self):
        result = annotate_markup(STYLE + SECTION, self.comparison)
        self.assertEqual(self.pairs, [("shift-repairs/jog-motion-360-before.png",
                                      "shift-repairs/jog-motion-360-after.png")])
        before, after = result.split("</figure><figure>")
        self.assertIn('id="ref-P277"', before)
        self.assertEqual(result.count('id="ref-P277"'), 1)
        self.assertNotIn(FIXTURE_LABEL, before)
        self.assertNotIn(FIXTURE_SVG, before)
        self.assertIn("<b>After</b> · " + FIXTURE_LABEL, after)
        self.assertIn('<button class="diff-trigger" aria-label=', after)
        self.assertIn(FIXTURE_SVG + "</button>", after)
        self.assertEqual(result.count('id="pixel-comparison"'), 1)

    def test_legacy_captioned_div_and_mixed_pairs(self):
        result = annotate_markup(STYLE + DIV + SECTION, self.comparison)
        self.assertEqual(len(self.pairs), 2)
        self.assertEqual(self.pairs[0], ("before.png", "after.png"))
        self.assertIn("<figcaption>After · " + FIXTURE_LABEL + "</figcaption>", result)
        self.assertIn("<b>After</b> · " + FIXTURE_LABEL, result)
        self.assertEqual(result.count('id="pixel-comparison"'), 1)

    def test_checkbox_overrides_page_search_input_sizing(self):
        style = '<style>input{flex:1;min-width:140px;padding:8px 10px}</style>'
        result = annotate_markup(style + SECTION, self.comparison)
        self.assertIn('.diff-pin{accent-color:#ffcf42;flex:0 0 auto;min-width:0;width:1em;height:1em;margin:0;padding:0}', result)
        self.assertIn('input{flex:1;min-width:140px;padding:8px 10px}', result)

    def test_identical_markup_callback_omits_overlay(self):
        result = annotate_markup(STYLE + SECTION, lambda *_: ('<span class="pixel-rate same">IDENTICAL FIXTURE</span>', ''))
        self.assertIn("IDENTICAL FIXTURE", result)
        self.assertNotIn("<rect", result)

    def test_missing_after_label_rejected_before_comparison(self):
        with self.assertRaises(ValueError):
            annotate_markup(STYLE + SECTION.replace("<b>After</b>", "<b>Unknown</b>"), self.comparison)
        self.assertEqual(self.pairs, [])

    def test_two_after_images_rejected_before_comparison(self):
        bad = SECTION.replace('alt="Shared jog panel · 360 × 360 · After"></button>',
                              'alt="Shared jog panel · 360 × 360 · After"><img src="extra.png"></button>')
        with self.assertRaises(ValueError):
            annotate_markup(STYLE + bad, self.comparison)
        self.assertEqual(self.pairs, [])

    def test_incomplete_pair_or_double_annotation_rejected(self):
        with self.assertRaises(ValueError):
            annotate_markup(STYLE + SECTION[:-10], self.comparison)
        self.assertEqual(self.pairs, [])
        clean = annotate_markup(STYLE + SECTION, self.comparison)
        with self.assertRaises(ValueError):
            annotate_markup(clean, self.comparison)
        self.assertEqual(len(self.pairs), 1)


if __name__ == "__main__":
    unittest.main()
