# Raspberry Pi settings software review

## Full guest attempt

The documented Raspberry Pi guest runner used the existing historical ARM64 image and boot files with offline networking and an ephemeral overlay. At 800×480, the guest stayed in boot and never reached a stable UI within the default 600-second wait. At 1024×600, the guest init system printed “Failed to start up manager” and froze. Both retained frames show a boot cursor against a black framebuffer. They establish no interface appearance. A matching current image that reaches the host UI is needed for guest boot and graphical display acceptance. No installed image or physical device was changed.

A retry using a previously qualified Pi package stopped before boot because the image had already been removed from the build host. An offline retry used the retained playback image and matching kernel/initrd with two emulated CPUs. At 800×480 the guest completed system initialization after 7 minutes 37 seconds, but the frame remained black at the runner's deadline (settings scenario exit 3). At 1024×600 the guest rendered the actual demo Printer status screen. Down, Down, Enter opened Print from media, and Delete returned to Printer status. The automated keyboard scenario exited 4 because its Settings click did not navigate. The retained Printer status frame shows Settings centered around (853,420), giving the next replay a coordinate verified against actual guest pixels. Both attempts used an offline ephemeral overlay.

The separate 1024×600 exact-coordinate replay exited before clicking. Serial output shows the root filesystem passed its check, while the devices labeled `bootfs` and `scdata` failed to appear. The guest entered emergency mode when `/boot/firmware` and `/data` could not mount. The only retained frame is entirely black at 1024×600 (PNG SHA-256 `5783f390865239d7fa721627c798a01ff560ddb78a7ae61e6aabd56f2ee357b4`). This run does not test the Settings coordinates. Read-only partition probes confirm that the historical image contains correctly labeled `bootfs`, `rootfs`, and `scdata` volumes. Both replays use one raw virtio disk with ephemeral writes, and the failed replay mounted the second partition as root. The relevant difference is startup timing. In the failed replay the mount jobs timed out at guest time 512 seconds, 19 seconds before device coldplug finished. In the replay that reached Printer status, coldplug finished at 175 seconds, before both mounts succeeded at 205–209 seconds. This supports testing a longer device-job timeout in the disposable guest before repeating the Settings click. Preserve the packet-free, ephemeral replay and the original image. The native Pi renderer remains available for the Settings visuals and interactions documented below.

| Retained guest frame | PNG SHA-256 |
| --- | --- |
| 800×480 black framebuffer | `94ed90ab5cbd201db34230580160c1aa76b41d278162395c11c85959e72f3ed0` |
| 1024×600 Printer status | `bec9205ad3ef280509ff8c7e62d4d5c60073e3a8da7bc17f30aa081b4678b235` |
| 1024×600 Print from media after Enter | `118d5feecb902757bfbd959fad1b6d64da5888c7c6051be235ae47a0e7b8c8a9` |
| 1024×600 Printer status after Delete | `90df66f0bafd00d864b0430645b39d903c05d779b4500e43c90e624862e9c32f` |

## Native Pi host route

The Linux frame-dump executable from receipt `ccb218aaaf574f3fa7e63dab9783417a` ran the Pi host setting handlers with `SC_HOST_TARGET=pi SC_HOST_EMULATED=1`, fresh state directories, and a disconnected controller. A disposable catalogue fixture linked to the actual shared Wi-Fi, Ethernet and login source files in the normal `data/screens/src/shared` mount. Launch with `frame_dump --sd SDROOT STATE OUT WIDTH HEIGHT --theme themes/material-dark.yaml`. A single fixture screen placed those three links in successive 64 px rows. Tap (120,32), (120,96) and (120,159), pressing Escape after each to return before selecting the next. This is native software with simulated network state. DRM, real networking, privileged login settings and production credentials remain unverified.

At both sizes the Wi-Fi fields and six actions fit. At 800×480 the status card starts after scrolling. At 1024×600 the first two status lines fit and the remaining lines are scrollable. The Ethernet screen shows the virtual-client explanation and disables the Ethernet-client action. The login screen clearly reads password login disabled but initially paints seven asterisks in its empty new-password field. See the [shared login field review](../shared/raspberry-login.md).

| Viewport | Initial screen | PNG SHA-256 |
| --- | --- | --- |
| 800×480 | Wi-Fi | `7d9d0e6cf15d27e59a85218d8e5f1c45de6dfd415a61295d382352e3faf2b664` |
| 800×480 | Ethernet | `48e17af2a8d06611e48e4e64bd5fbce4c4f806c4dc41fcdb88b4672634f7d00b` |
| 800×480 | Raspberry Pi Login | `353b54ecc8ca861444bda75d31df49a6d61cc3be7e0ae6e021f12cc35643c6f8` |
| 1024×600 | Wi-Fi | `cef3b4c0493a81f85a4b6a8ee667aa1b5d1b32f1e6b5e975fc3b081bd83637d5` |
| 1024×600 | Ethernet | `dcafa42c01539e57c882e0afdc14b780735305d4df2b8588973bcac0c11c8bbd` |
| 1024×600 | Raspberry Pi Login | `3106276ae67af6fe3f8a3d6eae0c946c7fd240621f1046fbe771b5b5742868ae` |

## Light and Blueprint Dark at 800×480

Repeat the native Pi host route with fresh disposable state. The SD catalogue fixture supplies its own theme, so replace its package `theme.yaml` with the selected bundled theme in the disposable copy. Changing the base theme argument alone produced identical Material Dark pixels. The explicit package-theme runs gave distinct images and zero failed reads or missing assets.

Wi-Fi's field placeholders and six action captions fit in both themes. The scroll cue marks the status content below the visible actions. Ethernet shows the early “Checking Ethernet” state, an empty address, a disabled client control and the virtual-network explanation. Login shows “New password” in the empty field. The complete password instruction wraps across two lines. Disabled actions are subdued in both themes, especially Blueprint Dark. Their explanatory text remains readable. No network or credential action was invoked.

| Initial screen | Light PNG SHA-256 | Blueprint Dark PNG SHA-256 |
| --- | --- | --- |
| Wi-Fi | `acf4855e7c2ff55a2c79084ae12f6d23f373460d077b1f81e277f6367a511897` | `c314ee4f23a6d3b5ef40517f8966afda8c354e3cf7118160ce4266b139c58ce0` |
| Ethernet | `31b37546ed4d0cfa3d8618cd79e8a9b732075fe1ebe465baf010bf0df35fe545` | `7e60703ad24b4a6b835cc55e55fd7cebc2dd6d3ea57a57e1fd2a025e649dd3f0` |
| Raspberry Pi Login | `1655ecebc789bacc6de9b8f3bb8275caef42a1fb4e6b0773fdea917ea265aae7` | `d0d73b1cc8709fedc9a78ec046bdce110aa46a5be4f06c3efb5f41def3c1fab2` |

## Cyberpunk Dark and Wi-Fi scroll at 800×480

The same native Pi host fixture with the bundled Cyberpunk Dark package theme completes initial coverage of all four stock themes at 800×480 for these three routes. The initial Wi-Fi fields and six captions fit. With `--wheel 250,350,-12` after opening Wi-Fi, the full status card becomes visible, including Network, IP address, Signal and Internet. The Back footer stays fixed and the cue changes from down to up. Escape returns to the launcher. Ethernet and Login keep their explanatory text and disabled actions legible. The renderer reported no failed reads or missing assets.

| State | PNG SHA-256 |
| --- | --- |
| Wi-Fi initial | `d16727230c96aca5729b35bf547d5ac6a84ae2f77d4945e84fb6ad81e9945fb4` |
| Wi-Fi scrolled | `04386ba0d7a71dd38fc162596ae06ed649b183706e6e22be7ff972916a92cc36` |
| Ethernet initial | `2aaaf27c7a0913a36589ad696eaf7a0fa6f1054091bb2be26434149c0f9b20e8` |
| Login initial | `404cbf68f7d2815f10fd9b0ebddc66e78aa891115c0e50300c4398a651a9d878` |

## Cyberpunk Dark Wi-Fi scroll at 1024×600

In the same native Pi fixture, open Wi-Fi with `--tap 120,32`, scroll to both extremes with `--wheel 250,350,-12 --wheel 250,350,12`, then tap the fixed footer with `--tap 512,565`. At the bottom the complete status card is readable and the cue points upward. Scrolling back restores both field placeholders and the “No network chosen” heading. Back stays fully visible throughout and returns to the launcher with focus on Wi-Fi. All frames reported zero failed reads or missing assets. No network action was invoked.

| State | PNG SHA-256 |
| --- | --- |
| Wi-Fi initial | `086fc259e6521d301a18b4649c18ca60aacb2a1f3a547299a3dee02bf0c72092` |
| Bottom reached | `8227ad7163e30e7ba9a85cdf9124bff36f94c8e3bf11953100df9b1ac7dee636` |
| Top restored | `74379887323774487cdfcd8c9c4008380844a7f45bc75d7548dd5e44b2997527` |
| Launcher after Back | `ed281758e12b4b18bd4f96d4bdf7b6535646c79d2a6c5c3df4b52a636cba2e91` |

## Extended device timeout replay

The disposable image sets the device timeout to 300 seconds. With the same two-CPU external-kernel emulation and isolated raw-disk overlay, device coldplug completed at guest time 470 seconds. `/data` and `/boot/firmware` both mounted successfully by 540 seconds. The application boot selector finished successfully at 953 seconds. The application unit orders its own start after NetworkManager, which was still processing configuration and reloads near the 1,200-second screenshot deadline. The run produced a boot-text framebuffer and did not reach the click. PNG SHA-256 `74bae8ce2ccf0116a3d47dfc7c1f13d8f3d3618bc3b092abcab037eeb6db4f0d`. The next replay reuses the disposable image and masks NetworkManager only in the offline guest. This isolates local Settings navigation and cannot qualify network or original packaged boot behavior.

### Offline boot result

The isolated guest with the NetworkManager mask froze during system manager startup at guest time 150.53 seconds. Serial output reports “Failed to start up manager” and “Freezing execution”. The runner exited 3 without an application frame or Settings click. Framebuffer PNG SHA-256 `5783f390865239d7fa721627c798a01ff560ddb78a7ae61e6aabd56f2ee357b4`. This run provides no evidence about Settings behavior. Native Linux Settings replays above still apply as renderer evidence. A guest replay should capture verbose system manager diagnostics before varying the boot configuration further.

## Local programs and invalidated selection

The shared Programs on this Pi screen now explains when a highlighted program disappears from the current library. It suppresses the retained review bounds and controller transfer or selection actions for that missing file. The current-engine replay at 800×480 and 1024×600 covers unavailable, empty, a capped 64-entry list, review pending, review failure, verified review, library refresh removing the selected file and an unavailable library retaining old metadata. Focus activation produced the expected synthetic review setting write. No transfer or machine request was dispatched. Native Raspberry Pi service and target rendering acceptance remain open.


### Native review, disappearance and recovery

The native Linux renderer from ni-build receipt `cb35b904a0f7485d8a5a4c05a5f7fb27` loaded the current shared screen from a disposable SD layout at 800×480 and 1024×600. An offline process namespace provided the repository's Pi review helper and two synthetic files. Touch selected the first file and Review showed its X, Y and Z endpoint bounds. The fixture moved that file out of the scan, then tapped Refresh. The native screen hid the old bounds, displayed the missing-program notice and disabled Review. Selecting the remaining file enabled Review, reported its distinct bounds and allowed Back to return to the launcher. Each replay produced ten frames with zero failed reads or missing assets. The controller was disconnected.

| Viewport | Missing-program frame SHA-256 | Replacement review frame SHA-256 |
| --- | --- | --- |
| 800×480 | `5e4f0dfccf5709c207186218785f8c5a823d02006e907cfcdd807763d22d3b85` | `04b9e27ada560f13ee8ba80097efbaac9410672ce4d90e1243b56fdec89560c4` |
| 1024×600 | `28fea058c6998a91df5652249acd4b1bae10aa2f2d40d2d6cd8e03760f7bd1df` | `08a2299c3695958c926bf3dad6473f7ef7d3a57f0d4c30d1904de9ab2cc81ce7` |

Both missing-program frames visibly highlight the remaining row while saying “Selected program is no longer listed.” The row highlight identifies the list cursor, while the message refers to the previous selection. Name the missing file in the notice so the operator can tell them apart. Verify the wording and wrapping with long filenames, and keep physical Pi input and display acceptance separate.


The revised notice names the missing file and asks the operator to choose another. Native Material Dark replays covered short names and a 253-byte filename at both Pi sizes. The full long filename wrapped above the fixed footer, the remaining row stayed visible, and Review stayed disabled until the replacement was selected. The replacement review and Back frames matched the baseline. The disconnected test used the packaged review helper inside an offline namespace. No controller transfer or selection was performed.

| Viewport | Short filename notice SHA-256 | Long filename notice SHA-256 |
| --- | --- | --- |
| 800×480 | `8252558c4154a52a65dab836effd9a1728a1a5ddd71e63807895edc0223b7eec` | `b2032cc66f66ca2e304a01898de9ff7dc9460c8f5311b3d81650e5af692d9427` |
| 1024×600 | `6d43dcf920ba58e888cf60a6295f51347ea78c1df1f04de8ad9a2ba51e9003aa` | `30029e9396f20fcca513b3e4a1a52bfedae9ad16050ad14da1e82e1341f6a500` |

All five compiled packs match the current authored source (ni-build receipt `7647873b47254c74a06fe276d6085954`). Both named catalogue browser captures retained their image hashes with the refreshed source digest. Physical Pi acceptance remains open.


### Entry and return from all authored callers

The repository has four authored callers for this Pi-only route. The native renderer opened the revised library through **Programs on this Pi** on Machine SD for CNC, Laser and Printer, and through Demo files in the 3D printer demo. Each caller ran at 800×480 and 1024×600 with its package theme and a disconnected synthetic library. The fixture changed the package entry to start at the caller. All 16 journeys entered by touch and returned using either the on-screen Back control or Escape. Each return restored the caller title and painted focus on the original Programs on this Pi button. All four caller source files matched the checkout. Screen and asset reads reported zero failures.

| Caller | 800×480 library frame SHA-256 | 1024×600 library frame SHA-256 |
| --- | --- | --- |
| Machine SD, CNC | `52242d014a88065f50e012a6838aaa3f99949c714aff055ec6366121d8fcd6cf` | `414d01ed35068e10a890e855e45beaedb01c608765f3cc7bc57d182acadf2886` |
| Machine SD, Laser | `10ace9cc0593643bbce4d35456e41b07a478beef9943448d0f4b70e8c70779c3` | `192965e97fcd7f815b548bbd5d30d31a6749831795cc7a044a9e6a7266b45344` |
| Machine SD, Printer | `ff0fb9db8576094e7c7c10e86c640c6f57066cc0dc9c054c5e0877fe0cfebcad` | `c61fbb7bf42d3b755d0675f3fd0f271e82880b6d2aed3c9a9805b3e2d34f7294` |
| Demo files | `ff0fb9db8576094e7c7c10e86c640c6f57066cc0dc9c054c5e0877fe0cfebcad` | `c61fbb7bf42d3b755d0675f3fd0f271e82880b6d2aed3c9a9805b3e2d34f7294` |
