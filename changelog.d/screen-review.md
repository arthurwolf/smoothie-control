### Added
- The screen reviewer shows, under the display, what each screen is for and up to three routes to reach it. The same notes sit in a comment block at the top of every screen file and do not reset existing review verdicts.
- Added twelve Smoothieware V2 machine fixtures and a live screen-review carousel that groups matching previews.
- Screen review links reopen the selected screen and display, with browser Back and Forward support.
- Added connected sample and disconnected live screen review modes with simulated controller replies and preview context in saved feedback.
- Added Up Arrow and a Skip button to advance screen review without saving feedback.
- Added a Review later verdict, Down Arrow shortcut, deferred-only review queue and screen grid filter. Added Ctrl+Space dictation with a live transcript and a Ctrl shortcut guide.
- Added a live screen-review workspace with a randomized queue, display matrix, keyboard verdicts and versioned notes, dictation and drawings.

### Changed
- The screen review app shows each set on its own simulated machine first and no longer lists forwarding files as screens.
- Redesigning the interface-set screens group by group (in progress): shared card, button, icon and spacing rules so each display size uses its space and screens state their purpose without instructional text.
- Review one case per supported layout, adjust its viewport with size sliders, and save the exact dimensions with feedback.
- Expanded screen review to a full-window workspace with a compact feedback rail and automatic side-by-side or stacked live machine previews.

### Fixed
- Restored screen review previews for themes with control insets by rebuilding the review client with the current shared engine.
- The screen review runner builds its renderer on the local machine when the build machine is unreachable.
- Screen review model calls may take up to 5 minutes, and Kilo Auto is retried when it picks a text-only model.
- Kilo screen review runner: pointer screens that open shared screens now render, a closed capture browser is restarted, each shared screen is reviewed once (its other users are listed in `shared-screen-users.jsonl`), size-limited sets skip unsupported displays, and the rate-limited Particle 1 reviewer is replaced by Muse Ember 1.1.
- Use the matching machine fixture first when reviewing a dedicated workspace. The Plotter turning-cycles screen now points to the Lathe interface and links back to the plot workflow.
- Keep the active interface usable when another interface is missing a required shared task or local callback.
- Include screens authored as compact JSON-form YAML in the screen review catalogue.
- Expanded Smoothieware V2 reviewer configuration coverage and enabled the simulated discovery, homing, and job capabilities used by authored screens.
