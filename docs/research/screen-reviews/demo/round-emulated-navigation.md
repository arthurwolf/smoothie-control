# Embedded printer demo on the virtual round ESP32-S3

The full-app firmware emulator booted with virtual SD unavailable and loaded the embedded demo. Reproduce with `firmware/tools/remote_validate.py emulate --internal-demo --task-dir TARGET` using a marked task output directory and the documented emulator workflow. The ni-build receipt `532d096cf9e24d1fad2e6e468238c6db` returned eight 360×360 framebuffer captures and 24 SDK tests with zero failures. Home, Settings and Wi-Fi each reported zero failed assets. All eight PNGs were inspected.

| Screen or transition | Visual review | PNG SHA-256 |
| --- | --- | --- |
| Initial Home | Captions and icon labels are intact. The two-by-two action grid fits inside the round chord. | `348fd3d5a237cc3966e7d7f625f51f84c64a4028e4d2a48729fcb5901ba8889d` |
| Home after simulated BOOT | The focus ring is clear around Print. No shift in the other controls. | `86670f3726e5502a0ab180699a9783266ee539a24b9b301ab65c4cc84d6a3cb0` |
| Print opened with simulated PWR | Three synthetic file labels, icons and times fit. Back and Home remain distinct. | `0f685d90cbefbd8821bdec13fb6a036bbea7b1be1c15a465cbf96380a4931ee7` |
| Home return from Print | Pixels equal initial Home. | `348fd3d5a237cc3966e7d7f625f51f84c64a4028e4d2a48729fcb5901ba8889d` |
| Settings | Four rows and footer fit. A lower marker signals the additional rows. | `8ca080a435104648c961ddef5ef5bb26b3595b43149d998f1311e93cb858002a` |
| Settings after focus advances to Wi-Fi | The scroll window shows the lower entries. Wi-Fi has a complete focus ring and the footer stays in place. | `bf23f737cf025fd7356f3d6723314793bdfb975f153098acbd1c3a7c5fd0dc17` |
| Wi-Fi | The empty network and password fields stay separate. The last pair of buttons meets the lower scroll edge. Filled fields, masking and the scrolled view are separate cases. | `5ddfb78df25ee7bba092ad091882380fcdc9f4fb9800925f4b87a57ee3534fb4` |
| Home restored from Wi-Fi | Pixels equal initial Home. | `348fd3d5a237cc3966e7d7f625f51f84c64a4028e4d2a48729fcb5901ba8889d` |

Input used the emulator's debug protocol. Physical touch, switch debounce, glass, production SD mounting, and real Wi-Fi remain separate.
