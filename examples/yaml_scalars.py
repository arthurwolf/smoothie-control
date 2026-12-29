# Historical screen authoring only. Do not run or import. Edit the saved YAML and its size variants directly.
"""Scalar writer shared by every Python script that authors restricted YAML.

Authoring scripts used to write each string as a one-line JSON scalar, which made expressions and prose
hundreds of characters wide. Long single-line text is now written as a folded block (`>-`) wrapped at
FOLD_WIDTH columns. The folded form decodes to exactly the original string: the reader joins the wrapped
lines with single spaces and `-` strips the final newline. Everything that cannot round-trip that way
(newlines, tabs, control characters, edge or doubled spaces) stays a quoted one-line scalar.
"""
import json
import textwrap

FOLD_THRESHOLD = 80  # strings longer than this many characters are folded
FOLD_WIDTH = 80      # wrapped text, including indentation, stays within this many columns
MINIMUM_TEXT_WIDTH = 40  # very deep nesting never squeezes the text below this


def can_fold(value):
    """True when a string is long enough to fold and survives `>-` folding byte for byte."""
    if not isinstance(value, str) or len(value) <= FOLD_THRESHOLD or ' ' not in value:
        return False
    if value != value.strip(' ') or '  ' in value or not value.isprintable():
        return False
    return True


def folded_lines(value, content_indent):
    """Wrapped, indented lines for the body of a `>-` block, or None when the string must stay quoted."""
    if not can_fold(value):
        return None
    width = max(MINIMUM_TEXT_WIDTH, FOLD_WIDTH - content_indent)
    parts = textwrap.wrap(value, width=width, break_long_words=False, break_on_hyphens=False)
    if ' '.join(parts) != value:
        return None
    pad = ' ' * content_indent
    return [pad + part for part in parts]


def scalar_lines(prefix, value, content_indent):
    """Lines that write `prefix` (for example `  key: ` or `  - `) followed by one scalar value.

    `content_indent` is the column of folded text, which must be deeper than the key or dash column.
    """
    body = folded_lines(value, content_indent)
    if body is None:
        return [prefix + json.dumps(value, ensure_ascii=False)]
    return [prefix + '>-'] + body
