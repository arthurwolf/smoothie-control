# Firmware web console

The firmware serves a separate browser console when its web console is enabled and networking connects. The CrowPanel 5-inch and Waveshare 3.49-inch default configurations enable it. The source is embedded by `firmware/components/sc_platform/CMakeLists.txt`. Its responsive browser layout applies across client widths independently of the attached panel geometry.

| Tab | Operator surfaces and remaining workflow evidence |
| --- | --- |
| Files | SD tree, empty and unavailable states, filtering, multi-selection, file viewer and dirty edits, upload/download progress, folder creation, rename, copy and delete confirmation |
| Config | Loading and load failure, editing, validation, save, save and reboot, outcome and return |
| Firmware | File selection and validation, upload and install progress, failure, installed image and reboot or rollback status |
| Screenshot | Initial, capture progress and failure, preview, full-size dialog, download, copy and auto-refresh |
| Console | Prompt, command output and error, completion, history, reverse search and in-flight submission |
| Shared | Connection and storage status, offline banner and recovery, notifications and operation progress |

## Keyboard and browser history

The baseline Chromium replay reproduced a stalled Right arrow from Files. Review also found delayed focus into Console, the command field intercepting reverse Tab, and the Screenshot fragment matching a button ID. The repair adds one keyboard tab stop, linked tab and panel names, manual activation and a browser history entry without anchor scrolling. The command field retains Tab completion and allows Shift+Tab to return to the tab list.

The same Chromium fixture passed at 320, 390 and 1280 CSS pixels. It traversed all five tabs by keyboard, verified selection stays put until Enter or Space, checked firmware read-state text, exercised Home and End, moved into and out of the command field and restored Console through Back. The HTML source SHA-256 was `631dc19ba59b687f9af64b3d7b1ee1787a424f7e3b8a40d096f51a261e0bc7fb`. All commands were handled by an isolated loopback fixture. The remaining operational states in the table, actual device behavior and a current embedded firmware build remain open.

Pointer activation also passed at those three widths. For all 15 tab and width combinations, the initial panel and page scroll widths matched their client widths.

The same fixture verified that keyboard activation opens the Files and Firmware pickers. A one-pixel fixture screenshot decoded to the expected red pixel. Enter opened its full-size dialog and Escape restored focus to the preview button at all three widths. Firmware install, reboot and actual device storage were outside these fixtures.

Two simulated HTTP failures during Files refresh triggered the offline banner, with the read failure still visible in the tree. The next successful probe dismissed the banner, announced recovery and allowed Refresh to fetch the empty tree at each width.

Config previously exposed Save during a delayed read. The editor now locks writes during load and save, reports a failed read and asks before saving and rebooting. The three-width fallback editor replay checked that canceling leaves file contents unchanged and sends no reboot request, changing tabs preserves the draft, a simulated save passes checksum readback, and failed Reload restores editing only after a successful retry. The Files replay also opened a text file from the keyboard, canceled and then confirmed draft discard, and restored focus to the tree. A notification blocked pointer navigation at 390 px in the baseline. Progress cards and notifications now allow pointer input to reach the underlying controls.

The reviewed Chromium initial-state contact sheets cover all 30 tab, theme and width combinations. The 320 and 390 px presets place the five tab labels in two rows of 44 px controls, with both hardware status indicators retained. All tab captions fit, and each viewport has equal client and scroll widths. The 1280 px layout retains a single row. An embedded target build covers this layout. A follow-up target build includes the file-action focus and pending command changes below.

Console kept its keyboard workflow at all three widths. Tab completed a unique command, a read-only simulated command produced a reply and entered history, the fixture's rejected command showed an error and returned focus, and Shift+Tab moved back to Console's tab.

Seventy extra viewport, tab and theme checks passed at 319, 320, 459, 460, 461, 700 and 701 px with a 32-character network name and IPv4 address. They cover both sides of the responsive navigation breakpoint and the compact dialog breakpoint. There was no page or tab-label overflow.

The desktop-width fixture reproduced focus entering an invisible file action. The action group now appears whenever it contains focus. At all three widths, Tab from the file tree revealed Open and Enter opened the viewer. During a delayed command, all three widths showed an explicit waiting status, accepted only one submission, left the prompt focusable for Shift+Tab, and kept focus on the tab after the response. The final source for these checks has SHA-256 `992c8368c6a814ff5dfdb2c2616936b3e52a449ffc3561de7a23c4f9c6d24067`.

The Firmware replay reproduced an available reboot action on an unselected image at all three widths. Reboot now requires an explicit positive field from the same firmware state that guards the action, followed by operator confirmation. Chromium verified an idle and failed installation keep reboot unavailable, an invalid image reports failure, a retry succeeds using the expected bytes and digest, pending reboot survives page reload, and canceling confirmation sends no reboot request. These are isolated loopback responses. The embedded target build covering this report and the final HTML is submitted. The firmware status source SHA-256 is `bede74d866ef5a5945200d18eeafc18e2345efabc24a95ab0cee5c94e8867128` and the HTML SHA-256 is `8a22dec60c6bc693ae6ffdab2bd346d838d07aca328ad3f5404185a3610ef183`.

A follow-up in the same three widths removed the selected image between readiness readback and the confirmed reboot request. The simulated server refused the now-stale action. The console reported the refusal, did not resend it, and disabled Reboot after refreshing readiness. No live reboot or install was attempted.

Screenshot recovery passed at 320, 390 and 1280 px. A corrupt fixture frame disabled auto-refresh and released the capture lock. Manual retry decoded the valid frame, released the lock again, and returned BMP and PNG files with matching names and signatures. Clipboard and real panel capture remain separate.

## Files refresh and selection

At 320, 390 and 1280 px, Chromium reproduced the same mismatch after Refresh. The rows lost both selections and Download selected still showed two. The revised refresh keeps selections by exact path, drops disappeared paths, restores the open folders and current row, and reapplies filtering. The three-width loopback fixture verified root and nested selections, count reduction from two to one, removal of an open folder, filter and breadcrumb recovery, and hiding Download selected after the last selection disappears. No page errors or physical storage operations occurred. The HTML source SHA-256 is `9962092890a59d208c9d5deb2aa02b3fc3d2da5c0b0898a0e2375ac1c91c11d6`.

At the same three widths, Download selected also returned both the preserved root file and nested file under their correct names with byte-matched fixture contents, then cleared the selection. The firmware target that embeds this HTML is queued for qualification.

After preserving the selection, the filter replay exposed a second issue. At all three widths, Delete and F2 opened dialogs for a selected folder hidden by the filter. The command handler now requires the current selection to be visible. Chromium verified that both commands stay inactive on a hidden row and F2 opens the correct rename dialog once the row is visible again. All synthetic dialogs were dismissed. Latest HTML SHA-256 `0535f01dda9f19cb2031de7ad46a24b8f8186bf4b1a4f9bd2ee7ed5c84dfb803`.

## Current routes, dialogs and remaining acceptance

Before the copy controls below, the HTML matched the selection and filter replay fingerprint above. The default route and invalid fragments resolve to Files. The five section fragments are `#files`, `#config`, `#fw`, `#shot` and `#con`. The source ships two page-owned dialogs, File viewer and Full-size screenshot. The Files row links to raw content through `/f`, which opens media or a download depending on the action. That endpoint serves file content and adds no operator navigation page.

| Surface | Retained evidence | Next verification |
| --- | --- | --- |
| Files viewer and browser prompts | Viewer entry and dirty discard return, filtered keyboard action guards, folder and row restoration, selected download byte readback. Rename cancellation, invalid name refusal, occupied destination, and retry with restored selection passed via touch at 320 px and keyboard at 1280 px. Chromium verified mixed-validity, all-invalid and refused upload batches at both widths. Upload overwrite cancellation, confirmed replacement and refused writes to folders or unknown destinations also passed at both widths. Invalid new file and folder names, per-row delete cancellation, refusal and explicit retry passed via touch at 320 px and keyboard at 1280 px. Successful creation, editor entry, focus return and refusal to overwrite also passed. | Physical SD persistence. Check touch and keyboard only paths for controls currently available by drag. |
| Config save and reboot prompt | Chromium at 320, 390 and 1280 px verified cancel preserves the draft and emits no writes, a bad checksum prevents reboot, a two-chunk UTF-8 save precedes one accepted reboot request, and Reload returns the exact saved bytes. Earlier tab retention, ordinary save and Load retry checks also passed. | Physical reboot and persistence remain open. |
| Firmware reboot prompt | Cancel, stale selection refusal, install retry, pending-reboot reload and confirmed synthetic reboot with updated running version and confirmation. | Verify actual reboot, slot selection and rollback on a machine-disabled panel. |
| Full-size screenshot | Keyboard entry, Escape and focus return, corrupt capture followed by valid retry and matching BMP and PNG. Chromium at 320 and 390 px also verified touch open and dismissal, focus return, exact clipboard PNG pixels, distinct feedback for a denied write and unavailable clipboard access, and successful PNG download after either clipboard failure. | Actual panel capture and clipboard on the embedded host remain open. |
| Console and shared status | Keyboard exit, delayed-command suppression, refusal and transport recovery. Chromium at 320 and 1280 px exercised 200 history entries after a failed response, including returning to the draft, repeated reverse search, cancel, no match and deliberate match selection without sending a command. | Current device-state reporting in the embedded host. |

Five retained ESP32 attempts for the embedded console ended with dispatcher exit 75. The firmware-readiness attempt recorded `remote worker stdout is not a single receipt line`. That receipt provides no qualifying current build. The current HTML still needs a source-matched embedded build and a machine-disabled console run on the supported firmware host.

### Copy without dragging

The Files row action now stages a file or folder for copying. The operator chooses a destination in the tree and uses Copy here. The selected source and destination remain visible during selection, and Cancel copy exits without issuing a command. The source folder cannot be copied into itself or a descendant. Chromium loopback passed file copy and pre-submit cancellation with touch at 320 and 390 CSS pixels and keyboard at 1280 CSS pixels. All three journeys issued exactly one copy on deliberate submission, showed the resulting file, and had no page errors or horizontal overflow. Tested HTML SHA-256 `19088b63ba4aeaa0c0a99725c3c33b7ecb3b3f4162dbdd48b987d700bd31c4e8`. Recursive folder copy, destination changes during refresh, overwrite, and the embedded build need separate verification.

The extended Chromium loopback passed at 320, 390 and 1280 CSS pixels. It verified folder copy with one nested file, disabled submission into the source folder, overwrite cancellation with no copy request, and explicit retry after a zero-byte reply for a nonempty file. The baseline had reported that incomplete copy as successful. The console now checks the reported slice count and source size before reporting success, and keeps the selected source available after failure. The firmware shell response format was checked in `sd_shell.hpp`. Tested HTML SHA-256 `5cdcda9d1af26e7bed7ef22e2756742f9b5df43b916218ee703ad519d5dc7cab`. Confirmed overwrite, refresh during selection and source-matched embedded qualification are still open.

On the same HTML fingerprint, the three-width replay delayed the file-tree read during Refresh. Copy here stayed disabled until the restored `/dest` row was available. Confirming overwrite then submitted exactly one request for `/dest/guide.txt`. No request preceded confirmation. The retained target build transport log contains two server timeouts, an empty worker stdout and no receipt. Current embedded qualification remains open.

### Nested file rows at narrow widths

A Chromium fixture opened three nested folders and measured a file row with a long name and five actions. At 320 CSS pixels the document grew to 381 px and the filename had zero visible width. At 390 px the page fit but the filename still had zero visible width and the file tree overflowed by two pixels. At 1280 px the name remained visible and the row fit. The compact row needs a separate line for the actions and bounded indentation so file identity remains visible while all commands remain reachable. This fixture opened folders by dispatching click events after ordinary label clicking stalled, then measured the resulting layout.

A machine-disabled build of the pre-repair console source was submitted for the CrowPanel 5-inch profile. The firmware build monitor is 1489. Its result has not been used as verification.

The repair bounds visual indentation, wraps the destination breadcrumb and places actions on their own line at widths up to 700 px. The compact action targets are 44×44 CSS pixels. Chromium opened six nested folders through ordinary clicks and passed measurements at 320, 390, 460, 700, 701 and 1280 px. No page or file-tree horizontal overflow remained. At 320 px the full filename wraps within 143 px of available width. At 701 px the desktop row truncates the long name and retains it in the tooltip. Tested HTML SHA-256 `582bfb3737f2e54bc97f5e5f9933ee140a1a227686e6f0dc450506874bc39918`. The file-copy interaction replay also passed at 320, 390 and 1280 px after the compact row change, before the final deep indentation and breadcrumb adjustments. A source-matched embedded build is still required.

On the final layout fingerprint, Chromium opened a text file six folders deep, read the exact fixture contents, and returned focus to its Open action. Touch opened and closed the viewer at 320 and 390 CSS pixels. Enter and Escape exercised the equivalent keyboard path at 1280 px. The regression replay also passed on this fingerprint for nested copy, cancellation, delayed refresh, incomplete-copy retry and explicit overwrite at all three widths. Both suites used an isolated loopback server and blocked external editor resources. The text viewer therefore exercised its fallback editor. No physical panel or SD card was used.

### Rename and retry

The baseline sent a move request when the Rename prompt received `folder/changed.txt`. The prompt only names the item and implies the current folder. Rename now requires a single filename component. Chromium verified tap at 320 and 390 CSS pixels and F2 at 1280 px. Cancel and invalid input emitted no request. A simulated refusal left the original file visible, and deliberate retry sent one new request and displayed the revised name after readback. Tested HTML SHA-256 `0aa1eb9c18e60dcfbf706faff7379933588fa9bef3760d9b9310becf31e89013`. This covers simulated file rename. Folder rename and actual storage remain separate.

Renaming an open folder previously discarded its expansion. After an acknowledged rename, the tree refresh now remaps the current folder, open descendants, selection, and staged copy source to the new path. Chromium verified a refused rename keeps the original folder and a successful retry keeps its child visible at 320, 390 and 1280 CSS pixels. File rename and the copy, delayed refresh, and overwrite regression suite also passed at those widths. This uses loopback storage at HTML SHA-256 `51d0760d42200d99c085f78a800a7a35acf2bd5778699ff99e6d2256adaf68a4`. Embedded qualification remains open.

### Create file and folder

New file, New folder and Rename share a single-component name check. New file writes only after the firmware reports the destination missing. A denied or failed storage lookup leaves the folder unchanged and can be retried. Chromium verified cancellation, invalid slash input, folder creation, existing-file protection, simulated storage refusal and deliberate retry through creation and editor opening. File and folder rename regressions passed on the same HTML at 320 and 390 CSS pixels with touch and at 1280 CSS pixels with keyboard. Tested HTML SHA-256 `eb7a1f486bd7eeb425abe250bd9d5274fb50ff65a0f9ae59ba51d6a68e71ed6f`. The lookup and write are separate firmware operations. Embedded and physical storage verification remain open.

On the same HTML fingerprint, the Chromium copy and refresh replay passed again at all three widths. Each accepted copy sent one request, a delayed directory refresh preserved the selected destination, and explicit overwrite sent one request. The storage and firmware responses were simulated.

The same HTML also passed the six-level folder replay. The viewer displayed the fixture contents and returned focus to the Open action at 320, 390 and 1280 CSS pixels. Both touch layouts retained 44×44 CSS pixel actions. The file tree showed no horizontal overflow at any of the three widths.

The five-tab Chromium regression replay passed on the same HTML at 320, 390 and 1280 CSS pixels. Files, Config, Firmware, Screenshot and Console stayed within the viewport with no internal horizontal overflow in the measured sections. The loopback offline-and-recovery scenario also passed at all three widths.

### File transfer results

The shared transfer card now exposes its final result as a status announcement. Progress text stays outside the live region so chunk-by-chunk updates do not queue announcements. Download completion names the downloaded file.

Chromium verified the current HTML at 320, 390 and 1280 CSS pixels against a simulated storage service. The status region exposed canceled overwrite, verified replacement, folder and unreadable destination refusal, mixed and invalid upload batches, and failed transfer. Download returned the exact three fixture bytes and announced the filename. A file copy issued one copy request and exposed the count and size in the same status region. This checks rendered accessibility semantics and service interactions. Screen-reader speech, embedded builds of this HTML revision, and physical storage remain open.

The same HTML revision kept all tested failed-upload results inside their cards at 320, 390 and 1280 CSS pixels, with zero horizontal page overflow and no lingering in-progress text in the completed card. The 320 px capture was inspected visually. The progress bar fills on failure too, so the error icon and outcome text currently carry the distinction. Machine-disabled target builds have been submitted for the CrowPanel Advance 5-inch and Waveshare 3.49-inch long bar. Verify the current console HTML is embedded in each receipt-matched application image before closing the build checks.

The Waveshare 3.49-inch long-bar build passed ni-build receipt `3e79ceae03bf4c2f94756e5b5e2e871c`. The CrowPanel Advance 5-inch build passed receipt `b33c9313a5a4450088895846ff777897`. Readback matched each application image digest to its receipt and found an exact copy of the current console HTML in both images. Physical acceptance remains open.


Both successful target receipts match the console HTML used in the transfer-result replay above. Their source manifests each differ from the current checkout in 14 of 701 inputs, with no changes under the firmware web component or in firmware composition. The receipts continue to support the console HTML embedding check on the tested images. Later transport failures leave compilation of the full current checkout unverified.

### Completion bar on unsuccessful transfers

Visual inspection at 320 CSS pixels confirmed that a mixed upload shows the outcome text and alert icon with no progress track. The capture fixture extended only the card dismissal delay. The card still uses an in-progress heading after failure, so outcome heading wording remains open.

A separate 320 px Chromium replay reproduced the heading defect with one successful file and one refused write. It verified the resulting error detail, hidden progress track and command sequence, then found “Uploading 2 files” where the card should identify the incomplete upload. The shared transfer card has three callers: upload, download and copy. Its terminal heading should describe each operation’s outcome while the detail preserves counts, file names, destinations and specific errors. Copy cancellation needs an explicit cancellation outcome.

The heading now changes when the card reaches a terminal state. Chromium at 320, 390 and 1280 CSS pixels verified complete and incomplete uploads, ready and failed downloads, and completed, cancelled and failed copies. The same replays checked the storage commands, the downloaded bytes, result messages and progress-track visibility. The source SHA-256 is `92d758d7ba5f1ad25bade76a91577cf7c04a5934890049783a796819a5b41398`. Both machine-disabled firmware builds contain the exact revision and each passed 24 emulated SDK tests. See [target qualification](../inventory/programmatic-recovery.md). Physical storage acceptance remains open.

Chromium reproduced a full progress bar after one file in a two-file upload was rejected. The shared transfer card now hides the progress track on failure, partial completion and cancellation. The outcome text and icon describe the result, while active transfers and successful completion retain the progress track. Chromium verified successful, mixed, invalid and refused uploads, successful and refused downloads, and successful and cancelled copies at 320, 390 and 1280 CSS pixels. A timing-sensitive assertion at 390 px passed on retry after capturing the rendered outcome before card expiry. The source SHA-256 is `6fb9af56ab854276a53e180edb7f2a9c62eb003cc3db3648a1cc1d75558aea9d`. Firmware embedding and physical storage are open for this revision.

### Live firmware file transfer in emulation

The full machine-disabled firmware guest served the exact reviewed HTML and passed the file transfer scenario. The guest accepted and safely retried a binary upload, returned the exact file and a byte range, rejected an unsatisfiable range and removed the temporary file. The returned virtual card also confirmed cleanup. This provides end-to-end evidence for those guest handlers. Physical network access, device capture and recovery or reboot remain separate checks. [Firmware qualification](../../../plan/2026-12-02-operator-workflow-coverage.archive-part-10.md)
