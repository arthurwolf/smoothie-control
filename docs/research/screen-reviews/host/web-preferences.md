# Browser Special presses and Favorites

Chromium headless, isolated storage, disconnected Printer demo, Material Dark, at 320×800 and 1280×800. The baseline bundle is from the runtime dialog wrapping build. Open Platform setup and inspect Special presses and Favorites.

- Favorites starts empty. Add a screen shortcut and a macro entry, wait for save, then move the second entry up. The end-of-list move controls are disabled and the order updates. The macro remains unexecuted.
- Enter 349 ms in Long press. The range alert appears and unsaved status remains visible. Restore defaults, choose Arrow keys with Back, expand the safe tester and press Enter on Click / Select. It reports an ordinary single press. No page errors occurred at either size.
- The baseline has zero pixels between the timing input and the next label. Its focus outline touches that label. Favorites has the same tight spacing between adjacent fields. The tester's first button and the explanatory line also touch.
- The shared host stylesheet adds 8 px between adjacent preference fields and around the tester buttons. With that source rule injected, the replay kept at least 8 px between the timing field and the next label at both widths. No captured region had horizontal overflow. The empty Favorites captures were byte-identical before and after, and the changed captures show separation around labels and focus rings.

| State | Width | Baseline PNG SHA-256 | Source-rule replay PNG SHA-256 |
| --- | ---: | --- | --- |
| Populated favorite entry | 320 | `ba025a07a99215c8eadab44bac8c143991814caaf3e7f77450c6ab90a89e119d` | `8be835e43e1445d62936f1dc23246eb19d039d14f26c10e368ddaaf45fb15c7d` |
| Populated favorite entry | 1280 | `a4d52e2e6537b70f14f877014bd7360b75ae32fcd6aa286cfa956b7577eddfce` | `78b2409f5db27a3bfddf143a015e5e22f4b2e2c5f43584a86fbae4cfb7254242` |
| Invalid timing fieldset | 320 | `8c6dc99ed70ad38dc672bdea299c90ec233e7a488280e165d4a8d0c6c1d21851` | `49513249c1f89bdcc6e1f3868fe9c6f84275a85ab8e500f5b2eddf2c53c1ef11` |
| Invalid timing fieldset | 1280 | `6f4bc4044f5ad2d724e0822426b80c6a624f03b77f19e736ee9998a9fd3ce1f1` | `ed18c40c8482f0fc7a4f30f43cc904cbfc81a32198c492d3af95301d3b8fe6d0` |
| Safe tester | 320 | `392af751a3cc80020e8de2b9f8fa5e4a1f3da88bd646965c2ae058a9281cb60b` | `873076b85c32e4bde40f86758ab61340eecd7687bb78028a81af99111c0e2ef1` |
| Safe tester | 1280 | `61de1768849453cf3e0606d213511125edc1a0b52b96e77cc9eb50a617aa672b` | `2ae96f94d705827fbc5d55bdd1f693767c7f760b1899e46550f1c8112bf0b423` |

The rebuilt Chromium bundle repeated both width checks and all interactions (remote receipt `a3b793f6eff3487fa3887f4659c9683d`). The four 320 px crops and the 1280 px empty and invalid-timing crops were byte-identical to the source-rule replay. The 1280 px populated favorite and tester crops have hashes `956cd2ee95b4ab1ab268a24d416e9f33b010e6babcb5dad147dd3192f3e377bc` and `4397c52cce89331ef165718a6dea4a092b4c9b2c2022fdc84dbe29a54554c93b`. Preference-service errors remain open.

## Switching schemes with an invalid draft

At 320×800, with Two buttons active, enter 349 ms, wait for the timing alert and select Arrow keys with Back. The baseline dropdown displays Arrow keys with Back while the Next mapping still identifies the Two buttons configuration. The selector capture is `30cbbdf96ae622a47af93783e7f26fffcb622cdf4ed4c0b4c32a208fd082e216`. The change handler now captures the requested scheme before awaiting the save and restores the visible selector to the active scheme when saving leaves the draft pending. Unsaved timing stays in the form. The existing gesture qualification now checks both the selector and the retained draft. The production build passed all 93 gesture checks at 1440 and 390 px, including retained draft and scheme, and the separate contextual-actions suite passed (remote receipt `9f74a27c97bd4fb581c51c7c8dda7206`). The rebuilt 320 px Chromium replay displayed Two buttons, kept 349 ms and retained the Next mapping. Its matched selector PNG is `5deb5ff5a6bdce46eb62c8910b5d412d574598dd5b00eb26d8fc04fad6f2bf98`. The Electron follow-up timed out opening its Settings child window and has no result for the rollback.

## Electron settings window

An isolated native Electron replay with the rebuilt production renderer opened Settings from the panel, selected Input and set the Two buttons long press to 349 ms. Attempting to switch to Arrow keys with Back kept Two buttons selected, retained the invalid 349 ms draft and showed the Next mapping and unsaved status. No page errors occurred. The first replay reached the expected values but matched both the Next mapping and the tester button. The targeted mapping check passed on retry.

The rebuilt renderer passed the same preferences interaction replay in the Linux Electron Settings → Input child window on an isolated X display. The Settings window minimum width is 700 px. The 700×800 and 1280×800 replays measured at least 8 px between the focused timing field and the next label. Both widths accepted the ordering changes and reported a safe tester single press without page errors. The fresh desktop fixture supplied no list of package destinations, so the favorite uses the plain path field. This verifies that alternate field as well as the browser's populated destination select.

| State | 700 px PNG SHA-256 | 1280 px PNG SHA-256 |
| --- | --- | --- |
| Empty favorites | `50f12c30891c572b3024ac65b24bf83493f6ebf8fbc425c17fb1bb3e90ae7f7a` | `7b73c3ead4ed25c12f54ee11dcbcbaa3b451fd28784ef67a95a8cb4094d67776` |
| Populated favorite entry | `117b12bd1074764b80d3a51866603b1b7d46eb9b589a60c622a2c8c86c82a559` | `8991e1fec357ca82e025af8321ee13d6c996e38c6fbd2a54851b122de798a7d3` |
| Invalid timing fieldset | `4cdb9a14536dec8ba5d9c0dc054dc69f99b6e96a61c6ed4bb3f6228d04b9ef5c` | `99f01eeae27698d0a9015f0ae9ef43874e9cd5f19ed592a816d8095fad10a747` |
| Safe tester | `706ba8cee40dfe90843ed049f5d36f7a6f184d2bf75a784d705013e15a060794` | `78745ef2f4752df3cc71cf3e81665e3f28e2ed4d0c14eb2c082ef05a3ab16a32` |

## Favorites capacity and reload

The isolated Electron restart replay preserved all 32 entries in order and kept both Add controls disabled after relaunch. Removing the last entry after relaunch restored the original 31-entry record exactly and re-enabled both Add controls. No page errors occurred.

Isolated Linux Electron Settings → Input loaded a labelled 31-entry fixture and added a macro through the production control. Both Add controls disabled at 32 entries. Switching to Display and back reopened Favorites with the same 32 entries and order. The database readback matched the original 31 entries plus the appended macro. Removing the macro re-enabled both Add controls and restored the original record exactly, with no page errors. This replay used the normal DOM handlers in the headless child window and covers the Settings section remount. Chromium supplies the full-reload coverage.

The rebuilt Chromium replay checked both 320×800 and 1280×800 with isolated storage. The macro and shortcut remained reordered after reload. Adding entries through the visible controls reached exactly 32. Both Add actions and the final Move down control became disabled. Removing the last entry restored both Add actions. The disabled actions remain readable and fit, stacked at 320 px and side by side at 1280 px. No page errors were reported. The action-group PNG digests are `b64a6b8709cedf8bdd70311072c55156f2b710902b0e313a05cb329957a7d50e` (320 px) and `ec7741ffb9935ed5b6566ac4b8634e7fee41d284569352a6b5d8a027baac0fe8` (1280 px). Electron capacity and reload remain unverified.

## Unsupported saved preference versions

Isolated Linux Electron Settings → Input preserved both synthetic version 2 records byte for byte. With values stored in the repository’s JSON string format, both sections displayed readable alerts, the timing fields were absent and Add screen favorite was disabled. A separate malformed-value fixture also preserved both records. In that case Favorites displayed a generic retry message containing `SyntaxError` because it parses the payload before checking the record version. Report the unsupported version before parsing its payload.

In isolated Chromium contexts at 320×800 and 1280×800, open the Printer demo, stage version 2 records with the value `{}` in the IndexedDB `smoothie-control-v1` settings store under `gestures.v1.two_button` and `favorites.v1`, then reload and open Setup. Both sections display readable alerts without horizontal overflow. The timing editor is absent and the Add screen favorite action is disabled. Readback after opening Setup matched both staged records byte for byte. No page errors occurred. Electron storage-error coverage remains open.

| Alert | 320 px PNG SHA-256 | 1280 px PNG SHA-256 |
| --- | --- | --- |
| Button preferences | `2a8f14c7c44b733a6dd41b633e6be396b33fc4bf6a21c2cd05ef39fe87e7cd44` | `57711d38b2d143f367c73dbdf4ae0100f662b3074cb6aa4bb48bb8386a74bc4f` |
| Favorites | `48fc57758847076ee365fdbf7fa55b9a9b12a2f3a1750f87f459e6c45094730f` | `889271cd5658c8a58fdd554f68b93b3a22e43343ebcd0e4b6a9677c930e8aad2` |

Favorites now checks the saved record version before parsing its payload. Unsupported records get a version-specific alert, while unparseable current records get an unreadable-data alert. The repository regression requires an unsupported, non-retryable result on read and write and verifies the original record remains intact. Production renderer and full browser-platform qualification are pending. The separate Electron capacity replay hit headless window and scrolling timeouts before all 32 entries could be verified.

The repository regression for version-first Favorites handling passed the full-suite attempt (410 passed, one timed out; ni-build receipt `1e7befe4fbe144289c51cdd0a3d5b9a8`). The timeout was the existing Printer demo adaptive document scan at the five-second per-test limit, while its companion scan took 6.5 seconds on the same worker. The full retry uses a 15-second per-test limit with the same assertions.

The source-matched production renderer and all 411 browser-platform tests passed on retry, including 134,432 assertions and the Favorites record preservation regression (ni-build receipt `0b2a83026cc44c268979b83e7e4fcba7`). The returned renderer archive digest and dispatcher cleanup were verified.

Mounted Chromium at 320, 390 and 1280 px and isolated Linux Electron Settings → Input all showed the rebuilt messages for both an unsupported version and an unreadable current-version record. Both Add controls were disabled, fixture records matched their original bytes after readback and no page errors occurred. The three Chromium widths also had zero horizontal document overflow.
