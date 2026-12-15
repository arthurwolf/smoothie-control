# Changelog fragments

For each branch or topic, add a file such as `changelog.d/encoder-navigation.md`.
Commit it with the change. Leave the [root changelog](../CHANGELOG.md) for releases.

```markdown
### Added
- Turn the encoder to scroll through long menus.

### Fixed
- Keep the selected row visible when the menu reopens.
```

Use only the headings you need from Added, Changed, Deprecated, Removed,
Fixed and Security. Start each entry with `- `. Link to project files with
`../` so links work from this directory.

From the project root, run `python3 tools/compile_changelog.py --check`
to validate all fragments without writing.

At release, `python3 tools/compile_changelog.py` groups entries by heading
under `## [Unreleased]` in the root changelog and removes the folded fragments.
This guide stays in place. Review the result before committing the release.
