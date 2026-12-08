# Browser interface chooser and package setup

Use a fresh headless browser context at 390×900 and 1280×900, with the interface qualification bundle served on loopback. Leave the controller disconnected. Inspect the Interface select before and after choosing 3D printer. Open Setup, expand the package URL panel, then load a synthetic individual file named `package.yaml` containing `malformed fixture: [`. No external origin is contacted.

The chooser presents eleven bundled interfaces plus the default/imported choice. On mobile, the Open SD interfaces button wraps to its own row. The selected printer description remains visible and Refresh machine configuration stays disabled while disconnected. Package folder and individual files have distinct labels. Selecting the malformed manifest leaves the Printer interface selected at both sizes. Closing Setup hides the panel. The two browser runs produced zero page errors.

| Baseline browser surface | 390 px PNG SHA-256 | 1280 px PNG SHA-256 |
| --- | --- | --- |
| Initial interface selector | `fca40ebda55ad8c83c0dfe51b53388df45a4c7463a3f544d6c019c394edad49d` | `03bc34e1161016757e5b64fc78b0ef9f9fd493f416619a662d61c9841741b441` |
| Selected Printer | `5e475ea591f1ff0990b113c1f6043242292dab84b861f0c9d91d69ab1cdab119` | `643205552da5c208c4a7a8d7b21abc257b99585b484f73629a6683ba6a95dee9` |
| Package setup | `2e166cafe412412dc3ba071f37d20637361d56af90624857227e64a66bad5769` | `4ccf2745400dac2564e6335e0243f0c2af16a781abea857f8a0adc6b95a93f93` |
| Rejected manifest | `ac4dbd2e8722e92329a6c40fbd15de3b6107610148870818e38b212fbfbf19a5` | `41e928ff816228dd5b6f788ab61deb994d60c76bd8980fff8771e21ae82186d8` |

The existing rejection reads “Unclosed flow collection” without naming the file. The shared browser manifest decoder now identifies `package.yaml` while retaining the parser details for both import and stored reopen. The Package setup description also drops the hard-coded demo screen count. The rebuilt browser comparison passed at both sizes. Other storage/error states remain open. The platform-native file picker was outside this replay.

The rebuilt browser passed the same malformed-file replay at both widths. It displayed “Could not read package.yaml. Unclosed flow collection,” preserved the selected Printer interface, and closed Setup successfully. The chooser screenshots were byte-identical to the baseline. No machine commands were sent. The updated rejection PNGs are `421adce5acde798f2e875c50063f940c1ffe38512d11559c647f521fe133ac9b` (390 px) and `4c9cdccf85a90ac4c9b89287930d7055376e55988913511760423b412eb680cc` (1280 px). The two-line mobile notice fits its panel. The same browser build passed 6,722 qualification checks with zero browser errors (receipt `46525b06db494ba0b22d0607bc22a6dd`).

Stored reopen also passed at both widths. In the disposable browser context, replace the selected Printer manifest bytes in IndexedDB with `different bad fixture: {`, then reload and use Setup → Select stored interface. The same contextual error appears and the invalid package stays inactive. Both error screenshots are byte-identical to the corresponding direct-import error.


## Package selection feedback over the panel

Import the local printer demo folder through Setup → Package folder, close Setup and select the 360×360 round preview at 1280 px host width. The fixed “Package selected.” status can cover part of the panel footer, including “Local demo.” The browser screenshot showing the overlap has SHA-256 `43f2d4503d3db19b2121b8a2c872fba79ff81eb8a6b9fca596ed351766c08376`. This was observed during the [status layout repair](../demo/home.md#status-layout-repair), which leaves the round variant unchanged.

The workspace presented success feedback through a fixed bottom overlay in `web/src/styles/shell.css`. All package selection paths use the same status from `web/src/App.vue`. The candidate uses the existing inline notice style above the workspace. It keeps the status role and its five-second lifetime. Local import and stored selection were replayed at narrow and desktop widths.

The 1280 px host baseline puts the fixed confirmation inside the round scene bounds immediately after import. Its full-host PNG SHA-256 is `1aacd9000116cd20be2cd6f0bbf4c2e93535fa50487eda393ee0a9d2b0fd3a44`. At 390 px and default Fit, the smaller scene ends above the confirmation. Both import and explicit stored reopen show the same fixed positioning at this width. Reload after persistence settles before choosing Select stored interface. The two mobile baseline PNG hashes are `44300bf96e5af6ecd40ab3df234151f4d8f45c1534cec7fad957875e04a43da9` and `a88708bfebc1e01c0ae88c6e67ae069bef753c0f4cc11cc75026821b3aa3e8b3`.

The desktop stored reopen also reproduced an overlap. “Stored interface selected.” covered parts of Tune and Settings at 1280 px (PNG SHA-256 `65d21fbbbbee42da2bdf0e3ec7c23e12b7232d0e7a3d2b279eff88e1e886d5b3`). In a same-bundle pilot, replacing the confirmation's class with the authored inline notice class put both messages 18 px above the workspace at 390 and 1280 px. The stored reopen captures show the complete labels. This is a layout pilot using the prior executable with the proposed class applied to the live status. The rebuilt bundle reproduced all four pilot images byte for byte.

| Host width | Local import pilot PNG SHA-256 | Stored reopen pilot PNG SHA-256 |
| --- | --- | --- |
| 390 | `095b5dabb6052a685d70c734e157b8581d0412819795bb610c9ca2e0e1893446` | `29b6c6cf63b107977d000acc682ce19a1c2c5f58296c78c6691272472fbcb703` |
| 1280 | `4f1ee2eb2c9ea269e2017b0995d1ecf9c02bd9db48f7b396c70689f71f476f95` | `019e7dfcfb7bb8805fa83c83f216dce774c9ed167d8d63cf3a50591cb45ca1e7` |

The same browser bundle rebuilt from the authored change (receipt `db05b3e4f30744abbb34114dd92df7f8`). Its archive digest matches the dispatcher manifest. Local import at 390 and 1280 px is pixel-identical to the pilot. Both confirmations have the status role and sit 18 px above the workspace. Separate runs completed stored reopen and embedded-demo checks at both widths. The embedded demo confirmation uses the same inline positioning. The notice occupies space while it is present and the workspace moves up when it times out.

## Browser storage recovery alert

At 320 px, a disposable browser profile with the stored “prior command outcome unknown” marker showed the reconciliation alert on reload. A synthetic storage-blocked notification exercised the other alert without involving a real machine or a second storage owner. Both fit in 296 px of available width and wrap to readable lines. The baseline PNG SHA-256 is `4de8b63f93388b6a1b234346beee7a2eda6a483d0a9a7862d2a4e2f1fea05a39`.

Retry storage left the storage warning visible on the baseline. The warning was local to the shell even though the recovery action was shared. The candidate tracks the alert in common presentation state and clears it on successful recovery of the same application, provided no newer block was reported. Browser and desktop use the common recovery method for startup and Retry storage. The independent command-outcome alert remains governed by its stored marker. The rebuilt browser and Linux desktop recovery checks are recorded below.

Actual two-tab contention reproduced the same 320 px baseline image. In one disposable tab, hold the version 1 database open with the old object-store schema and the synthetic outcome marker. In another tab in the same browser context, open the application so its upgrade is blocked. Close the holder after the warning appears. The application restores the prior-outcome warning, and Retry storage still leaves the stale storage warning visible in the baseline. This establishes the defect with an actual IndexedDB upgrade event.


The rebuilt renderer (receipt `d7a20ee1c49344568a8c8a9ee94b3100`) reproduced the two-tab blocked frame byte for byte. After the old owner closed, Retry storage removed the stale warning and left the prior-outcome warning visible, with zero page errors. The recovered 320 px PNG SHA-256 is `d39e0a322c59ed992b08e75c5ddaea0d537780b862514bad82bc139bd281ba73`. See the [desktop recovery check](desktop-windows.md#storage-warning-across-windows) for the shared Settings retry.


### Pending built-in choice and cancelled SD access

The common interface picker retains the last active choice while it downloads or opens a candidate. The pending message names the operation and disables competing actions. A rejected asset or cancelled SD picker leaves the previous choice visible and exposes the error. A chosen built-in package is matched to its activated interface identity, including when a manually imported package uses the same manifest ID. The live status now contains the announcement text independently of the refresh button.

Rebuilt production browser output from ni-build receipt `31182a779b8d49fcb9fe406244b6dbfd` matched the artifact digest. Headless Chromium replay passed at 320, 390 and 1280 px in the web host and at 620 and 940 px in the desktop settings renderer with a simulated desktop bridge. Each case delayed one fetch, rejected it, successfully retried Printer, and cancelled a synthetic SD folder grant while retaining Printer. The replay verifies the shared settings content and continuation. Native operating-system folder picker behavior remains open.

### Package directory and validation feedback

The browser chooser integration below verifies file delivery and preservation of the active preview separately from the directory grant.

The shared Package setup panel now identifies the pending directory choice and validation stages and disables competing imports. The production web build and archive digest passed in ni-build receipt `1aefd48b9d8642c88c0f186a3ba2957a`. In Chromium, the web host at 320, 390 and 1280 px and the desktop settings renderer at 620 and 940 px announced the directory choice and disabled file inputs. Cancelling via a simulated picker restored the inputs. A held URL request showed the validation status, disabled file and URL inputs and storage retry, and restored the controls when the request failed. The desktop bridge and operating-system picker were simulated.

### File and folder chooser integration

The production Chromium host from ni-build receipt `1dcf6b73afe84438bcc85a2258853202` opened both package file inputs at 320×800 and 1280×800. In each individual-file replay, supplying an empty selection left the active Printer demo in place. Selecting only a screen produced an error naming the missing manifest and preserved the demo. Retrying with a valid manifest and screen replaced the demo with the uniquely labelled fixture. The folder input imported the same two files from the isolated fixture directory at both widths. These checks cover chooser events and package selection. The operating-system window and its directory-cancel interaction remain outside the headless replay.

### Shared screen dependencies in local imports

The Universal family folder opens Home on import. Opening Favorites from Setup then fails when the folder lacks `shared/gestures-v1/favorites.yaml`. The complete local package, assembled with the documented shared library, opens the saved Alarm review shortcut and restores focus to Move axes on return at 172×640, 640×172, 600×450 and 1024×600. The bundled Universal interface passed the same four replays. Package setup now tells operators to include `shared/` when their package uses shared screens. When a local dependency is missing, the runtime offers two recovery paths directly in the error. The production browser build and 55 focused tests passed in ni-build receipt `6fee5ae3b63d4b389c798413dca91f16`. Chromium verified the import instruction, visible recovery message and preserved Home on an incomplete local import at 172×640. The rebuilt browser also passed all four Favorites open and focus-return replays for both complete local and bundled Universal packages. The same renderer with a simulated Electron bridge displayed the package instruction at 620 and 940 px. An incomplete import kept Home visible and announced the missing file in Settings. Reimporting the complete folder and waiting for import to finish let the operator open Favorites directly. The native file chooser was outside this replay.

### Browser storage blocked by another tab

The production browser from ni-build receipt `2b8888684e8c4d11896a6912b25ac3eb` displayed the storage alert at 320, 390 and 1280 px when another tab held a real prior-version IndexedDB connection open. After the other tab closed, Tab and Enter on Retry storage cleared the alert and the Printer demo loaded. A parallel pointer replay passed the same three widths. Both used fresh browser contexts and an isolated local origin.

A separate fixture refused the application database open with a synthetic browser SecurityError. At all three widths, Package setup offered temporary storage, showed that changes were temporary, and opened the demo. Reload returned to the storage refusal with no stored interface offered. The native desktop storage path remains separate.


### Controller configuration discovery

The production Chromium host passed configuration discovery at 320, 390 and 1280 px using an intercepted local WebSocket. The chooser disabled Refresh while the initial read was pending, explained that the configuration was unavailable after an explicit missing-file reply, and enabled Retry. The second read presented CNC, spindle and probe. Disconnect restored the disconnected guidance with Refresh disabled. The next connection returned an empty configuration and displayed the unknown-machine guidance. Each replay sent exactly three read-only configuration requests and no actuation. The chooser source digest matches the production receipt `2b8888684e8c4d11896a6912b25ac3eb`.

A separate invalid endpoint attempt reproduced an unclear validation message. A WebSocket URL with an unsupported path was rejected before opening a socket and the form stayed available, but the error said the endpoint exceeded its encoding bound. The shared validator’s accepted WebSocket path is `/command`. The browser-host validator now gives transport-specific correction guidance and preserves the same acceptance checks. The production replay against the old build fails on the expected message with no socket opened. The updated production build and all 130 machine-service tests passed in ni-build receipt `422886d033aa417389bb3e05852e1ab8`. Source and output digests matched, and dispatcher cleanup was verified. Rejected WebSocket and HTTP paths displayed the appropriate guidance and kept the form editable at 320, 390 and 1280 px in Chromium and at 620 and 940 px in the Linux desktop Settings window. Chromium observed zero network attempts for the rejected inputs. The valid intercepted WebSocket discovery, Retry and disconnect replay also passed again at all three browser widths.
