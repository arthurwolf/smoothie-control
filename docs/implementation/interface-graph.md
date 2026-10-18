# Live interface screen graph

The browser workspace offers **Screen graph** beside the interface chooser. Its native dialog maps the selected package's authored screens and navigation actions, highlights the current screen by package path, and opens a selected screen through ordinary replacement navigation. Replacement preserves existing lower history without filling the navigation stack through repeated graph exploration.

The map supports background dragging, wheel and button zoom, fit-all, centring on the current screen, and title/identifier/path search. The adjacent screen list provides keyboard-accessible navigation and full route labels/conditions, including on narrow displays. Escape, the close button and backdrop close the dialog. Native modal focus and background inertness are retained; simulated controls yield keyboard ownership to open dialogs.

## Design and implementation plan

1. Read the admitted immutable package inventory through the browser repository, pin the revision while reading, and decode YAML screens with the same registry and limits as the runtime. Include extensionless YAML media types and exclude theme documents. Never dispatch actions while inspecting content.
2. Collect navigation and history-dependent Back actions from expanded component trees, variants, events, lifecycle actions and timer chains. Preserve visibility, enabled and action conditions as metadata. Build deterministic breadth-first columns; retain disconnected nodes and cycles.
3. Expose revision-bound graph reads and screen navigation through the browser application. Reject unknown paths and obsolete package revisions at admission and queued dispatch. Subscribe the dialog to package activation and live runtime snapshots; use the actual current screen path rather than assuming identifiers are unique.
4. Review integration, modal keyboard handling, activation races, exports, document classification and source documentation. Keep this source-only under the user's retained no-compilation/no-testing instruction.

## Interpretation and limits

This is a map of authored navigation possibilities, including conditional routes, rather than a claim that every route is currently enabled. Dashed routes have conditions, described in the list. Back has no fixed destination because it depends on the live stack. Search dims unmatched map nodes while preserving route context. Missing targets and unreadable documents are reported as graph notes.

Plugin-generated screens and dynamic plugin navigation cannot be inferred from YAML; graph notes explain this when plugin actions are present. A plugin-only current view has no authored graph node. Screen nodes show authored titles and paths rather than fabricated preview screenshots.

Graph inspection performs no lifecycle, plugin or machine actions. **Opening a screen runs its ordinary entry and leave actions**, under existing runtime permissions. The dialog states this before the graph. Graph navigation errors also reach normal host diagnostics. It does not change machine permissions.

## Source review

Reviewed the public exports, immutable repository reads and pin release, graph extraction, stale revision guards, queued navigation, exact path projection, package-ready reload, reactive highlight, pointer controls, search and native dialog lifecycle. Independent source review identified the activation race and document classification gap; both were corrected. The modal keyboard guard was also strengthened.

No compilation, tests, browser execution, screenshots, deployment or device operations were performed. Rendering and runtime interaction remain unverified.
