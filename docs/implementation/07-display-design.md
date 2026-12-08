# Adaptive display and panel design

## Intent

Smoothie Control is an instrument for operating machines. The redesign puts the panel first, separates preview tools from machine controls, and makes visual hierarchy carry meaning: job identity, machine state, thermal values, primary actions and contextual return paths. The host uses a quiet workbench with a compact display/theme toolbar and an optional setup inspector. No decorative telemetry or unsolicited animation is introduced.

Four theme languages share geometry and behavior: Light uses clean white surfaces with cobalt actions; Material uses layered graphite with periwinkle accents; Cyberpunk uses plum-black with restrained mint and amber emphasis; Blueprint uses deep blue, technical separators and clear cyan values. Theme tokens, rather than four forked apps, carry the differences. Typography uses measured system sans, with explicit display, metric, title, section, body and caption roles.

## Display model

Sixteen presets include the documented 360 × 360 round ESP32 display, its square equivalent, additional square/portrait panels, 144p, VGA, 720p, 1080p, 1440p, 4K and wide consoles. Fit changes only visual zoom. The runtime receives the selected logical width, height and shape; pointer mapping uses the transformed surface bounds. Actual-size mode permits inspection without shrinking. Display changes preserve the runtime/content session and replace owned DOM listeners/observers through mount retirement.

Round content respects the core's inscribed interaction-safe square. Compact, standard and expansive content variants adapt hierarchy and menu organization; they do not globally shrink a desktop screen into a circle. Very short screens keep essential navigation and independently scroll their main content.

## Review new adaptive designs

Use the [screen design rules](../screen-design-rules.md) for current authoring policy. The display model above records the redesign's original baseline. Current round layouts use the shared engine's chord default, with safe-square and fractal available as explicit choices.

For new or revised screens, compare the primary task and reading order across round, short and wide variants. Retain the same action meanings, return routes and active context. Review logical geometry and then separately check physical hit areas, mounting angle, viewing distance and input behavior on target panels.

For operator-facing views, allocate the compact layout first to persistent machine state, active alarms and the current task. Wider variants can show supporting previews or diagnostics beside the task. Exercise combined faults, uncertain delivery and operator recovery in fixtures before evaluating behavior under physical shop conditions.

## Plan and acceptance

- [x] Add logical display presets, fit/actual-size workbench, theme switcher and optional setup inspector.
- [x] Redesign all 30 printer screens with intentional status, navigation, forms, confirmations and focused compact/round layouts.
- [x] Tune all four shared theme token sets and renderer/measurement details consistently.
- [x] Verify preset geometry, scaled input, round clipping/safe targets, all screen routes and all themes in actual desktop/narrow browser captures; critique and refine the rendered result.
- [x] Publish the verified compiled preview and record exact validation and limitations.

Final remote receipt `3ee76f5ae8124a51bb9e181e06b75c7d` passes all eight stages: 36 tests / 9439 assertions; strict production, test and tooling TypeScript; Vite production compilation; 14 existing platform browser checks; 72 demo checks; and 672 adaptive-design checks (758 browser checks total). The design matrix traverses all 30 routes in all four themes at round 360 × 360, square 360 × 360, 720p, wide 1920 × 720 and 256 × 144 geometries. All sixteen presets in each theme verify exact logical dimensions/shape, unclipped home action targets and absence of page overflow. Additional browser checks cover committed/draft edits across remounts, preset session state, narrow resizing, actual-size horizontal scrolling, URL restoration and scaled pointer navigation.

Actual desktop and 390-pixel Chromium captures were reviewed for hierarchy, clipping, contrast and round/square/desktop/wide/short-screen behavior. The final receipt reports no remote source changes; all 83 returned artifact hashes and byte lengths match. Current compile/test inputs match the checked snapshot; the only later executable-source change is the preview launcher's printed instructions, which now name the current header button. Remote cleanup is verified.

The compiled preview is published at **http://127.0.0.1:18474/?display=esp-round**. All five served build files returned HTTP 200 with hashes matching the qualified artifacts. Publishing copied fingerprinted assets before replacing the HTML entry, then removed exactly two obsolete generated assets. The task-owned loopback static server continues running; no service restart, hardware access or Git mutation occurred. Restart after reboot with `PORT=18474 bash web/scripts/serve-preview.sh`. Open **Printer demo**, select display size, and switch Light / Material / Cyberpunk / Blueprint in the toolbar. No unresolved software dependency remains for this browser redesign.

## Source inventory

- `web/src/App.vue`, `display_presets.ts`, `components/DisplayStage.vue`, `components/RuntimeSurface.vue`: display/theme toolbar, URL state, optional setup inspector, fit/actual-size stage and explicit logical viewport mounting.
- `web/src/styles/tokens.css`, `styles/shell.css`: responsive workbench, four theme treatments, focus/hover states, reduced motion and narrow layout.
- `packages/browser-platform/src/composition/types.ts`, `composition/create_browser_application.ts`: validated logical display overrides, core resize and retirement of mount-owned resources.
- `packages/browser-platform/src/render/scene_renderer.ts`: semantic DOM styling hooks, actual progress fill and canonical scene geometry.
- `themes/{light,material-dark,cyberpunk-dark,blueprint-dark}.yaml`: color, typography and density roles, preserving shared behavior.
- `demos/3d-printer/source/{content.json,author.py}`, all 30 screen YAML files and `package.yaml`: portable content, deterministic authoring and digest manifest.
- `packages/browser-platform/src/test/080-printer-demo-integration.test.ts`, `web/scripts/qualify-{browser,demo,design}.ts` and `web/scripts/qualify-remote.sh`: package/variant invariants, real-pointer route matrix, scrolling/edit/reload coverage and remote-only execution. Root `tsconfig.json` excludes generated web output from source checking.

## Rendered critique and corrections

Actual Chromium captures exposed clipped desktop action cards caused by measuring percentage widths before flex allocation; percentage flex bases now resolve against allocated rows. Different adaptive roots reused binding-cache identities for different expressions; binding and input identities are now stable across roots. Round home content removes redundant Back/Home controls. File review removes repeated navigation and metadata disclaimers already carried by the persistent demo warning. Primary confirmations and destructive cancellation retain hierarchy in compact layouts. Progress includes units, long text wraps to measured height, and the current navigation section stays highlighted for descendant pages. Narrow fit reserves bezel clearance once rather than subtracting CSS padding twice. Success feedback expires while errors remain visible.

## Limits

This is an original demonstration and preview workbench. No machine command is issued by demo content. Logical display selection is not physical-device emulation; the round safe square follows the current core contract. The 144p preset necessarily uses smaller targets and is not physical touch qualification. Browser checks use Chromium on Linux, system fonts and the selected logical geometries; Safari, Firefox, hardware displays, touch firmware and pixel-identical cross-target output are unverified. Number editors are screen-local; preset actions update separate session state. Session state survives display remounts but does not claim persistent printer configuration. Research assets and canonical core/native sources are untouched.

## Changelog

Replaced the basic browser/demo presentation with an adaptive instrument workbench and redesigned 30-screen portable panel content. Added sixteen logical display formats, round-safe layouts, four restrained theme languages, explicit fit/actual-size controls, URL-restored preview settings and expanded browser qualification. Source and rendered evidence remain distinct from physical hardware qualification.
