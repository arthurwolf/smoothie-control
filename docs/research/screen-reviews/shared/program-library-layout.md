# Shared program library layout

[Local programs](local-programs.md) and [Mounted programs](mounted-programs.md) had fixed single-row footers that shrank labels to a few pixels in small and round scenes. Both canonical recipes live in `examples/shared-screens/device-v1/responsive/`. The Pi-enabled Jobs pages for CNC, Printer and Laser enter Local programs. Its Media action opens Mounted programs. Default browser access for these checks was a direct qualification graph visit.

The authored footer now wraps entire buttons while preserving a continuous list viewport and fixed outside controls. Each screen has a short readable heading; its route metadata and list accessible name remain intact. The visible Media caption keeps Mounted media as its accessible name. All node IDs, actions, bindings, visibility predicates and enabled conditions matched the original parsed source.

## Browser replay

Use the browser qualification harness from receipt `c9ba73d59b204e04811b52e8f43fbb1d` and substitute the two current YAML assets at the package server. Open the two shared paths through the CNC mount at 144p, ESP round and 720p. All six candidate scenes had single-line button labels within button bounds, with two rows on round. The empty library and no-media states remained readable. Round and landscape leave room between labels and key hints. At 256×144, hints still overlap the ends of Refresh and Back on Local programs because the shared engine emits hints even when it suppresses the gutter on narrow controls. That residual is tracked as a shared issue.

All three candidate interaction cases used the accessible Mounted media action to open the second screen, and Back returned to Local programs. Round used Enter to activate Media. Review and Import stayed disabled in the unavailable and empty states.

| Browser round scene | Before PNG SHA-256 | After PNG SHA-256 |
| --- | --- | --- |
| Local programs | `efe48868a56a5bb44907e20cc881935042928cfcf3e0248aabb9a961ac00d6ee` | `13769e87daa0980f20ee6876be9916b502aa2b6a12c5504843fc7b32c8178f09` |
| Mounted programs | `b2a371da74fa8095cd246c82e237563d5e95b96b58ed231f2ce1f337effd4553` | `89480c9b48ae2e2cb409fefb31b71fde66816bfc22ef0bdb11c6b684e6b2a286` |

## Native replay

Use the corrected Linux renderer from receipt `ccb218aaaf574f3fa7e63dab9783417a`. Run `frame_dump --run examples/shared-screens/device-v1/responsive local-programs.yaml OUT 172 640 --theme themes/material-dark.yaml` and repeat for Mounted programs, 256×144 and 800×480. For the baseline, use the committed versions in a disposable directory. All 12 frames completed with zero failed reads or missing assets. Native labels are readable at all three tested widths and the long-bar footer wraps as intended.

| Native 256×144 scene | Before PNG SHA-256 | After PNG SHA-256 |
| --- | --- | --- |
| Local programs | `432addfe5c96cee19542c3d2517b9e4cd42c73585a17083b24bc1bd5f07d94ec` | `d80459db82224ce177529ba99f0e463ce1b3083ca4867c9da5441c1f7a161815` |
| Mounted programs | `98d28ef9b267231f1182d9658873681aa3bac153d3776c4c6331c96048bc3f5b` | `166a3c85ce1dfb316eb34e3d078051394cee6f483ee3c85aa87c3fca71f02262` |

The screen compiler produced all ten packs for the two routes across the five target modes. Every returned pack matched the expected size and header. The remote build receipt is `7102b8650b0547f79c2ff8bc6aec9214`.

## Raspberry Pi host behavior in isolation

Run the Linux renderer with `SC_HOST_TARGET=pi SC_HOST_EMULATED=1` and its installed-content `--sd` path. A disposable package links to the actual shared screen path. Seed 24 small synthetic programs. Mount the repository's packaged review and import helpers in a private filesystem namespace with a synthetic mounted volume and private `/data/programs`. Leave the controller disconnected.

The list scrolled at 800×480 and 1024×600. At 800×480 a touch replay selected fixture program 19, reached Review, and showed the expected X, Y and Z endpoint bounds. A separate replay entered Media, selected the single synthetic listing, imported it and returned with Back. The imported file matched its source byte for byte. An earlier run without the installed helper showed Program review unavailable, which confirms the error layout. The installed Pi image and physical touch remain open.

| Isolated Pi host frame | PNG SHA-256 |
| --- | --- |
| Scrolled library at 1024×600 | `013ab338150eac7063a5af381de63a220f353cba4dfce9731c1f022e9c14d83a` |
| Completed Review at 800×480 | `852391a4f81e581c24bd212cea296175c791504d9fc957c79f0774ead8cb6895` |
| Completed import at 800×480 | `1db36311f7996fcb8b775f37c47a6a81a047fc96f2e9d4925cfd516b4baf4bc3` |


### Mounted media scan failure and stale selection

A native Pi-mode replay opened Media from the local library at 800×480 and 1024×600. An offline helper fixture returned a first-scan error, a successful retry listing one file, and a final refresh replacing that file with another. The first failure showed “Mounted programs unavailable” with Import disabled and Refresh available. On retry the list populated and selecting the file enabled Import. After the final refresh the visible row changed, but Import remained enabled for the preceding selection. Activating it showed “Program no longer listed. Refresh and select it again.” The native host refused the stale selection before invoking the import helper. The local library retained its original file, and Back restored focus on Media.

The Pi host now publishes the exact keys from the latest scan alongside its list. The screen disables Import for a missing key and asks the operator to choose a current row. A refreshed file at the same path can have a new selection token. The host still checks the exact key when handling Import. Both named browser catalogue captures matched the previous image hashes with current source. All five compiled screen packs matched the source and artifact digests (ni-build receipt `931d381fce1748cf8854704c44a62aa1`). The first native build timed out downloading its pinned graphics dependency before compilation (ni-build receipt `0931b41e3fdb41a7acd819750d0d5d38`). The retry built the native Pi renderer using the same pinned archive over IPv4 (ni-build receipt `44bb906b78584e00a4a2d04906e46ded`).

| Viewport | Scan failure SHA-256 | Stale Import enabled SHA-256 | Host refusal SHA-256 |
| --- | --- | --- | --- |
| 800×480 | `cfc74f29b237d490372639c7bb1ecccc0b1c5ee4c81d62832150dcb64c114313` | `7421f0bf55458981dad26e017bf6004c4ff6090d6c84dac2907a6252eadc3b29` | `f60bd3e971aad72e3c45355f67bfeb8204a573ae5c389de67f0b6dfa4b8f4706` |
| 1024×600 | `562d06e377827daabae93d36bcdf799ee4a583c49923f54e64f301703a7b2e0b` | `7f62116a1432d9199bf3ee453c005c2dd0f7ee23a02a7bb6775eea055558e452` | `9fb863c8ca5eb47682fb27e10732b3c48ce5d137926501ca8199ee8ef1336217` |


The rebuilt renderer passed four simulated journeys across both Pi sizes. Each journey covered a failed scan, a successful retry, selection, and a refresh that either removed the listed file or changed the selection token at the same path. The stale Import tap left the frame unchanged. Selecting the current row enabled Import, and only the fresh token reached the fixture helper. The fixture refused the request without writing. Back returned to Local programs with focus on Media. All 56 captured frames matched their recorded hashes and had no failed screen reads or missing assets. Physical media acceptance remains open.

| Viewport and refresh scenario | Disabled Import frame SHA-256 | Return to Local programs SHA-256 |
| --- | --- | --- |
| 800×480, replacement | `a013c9288d164da084ea7a02757e64db523ec0fa56fb3f41901ee70a5762cf45` | `79ab3d13948e98dcae7238153a1db6e29f9a83e8be00f9986bcdb5ce39f77000` |
| 800×480, renewed token at same path | `c8debf90c7cf573b6670ec46931ebb7b19bd961a4f8771fbc5d6811e5c59ff08` | `79ab3d13948e98dcae7238153a1db6e29f9a83e8be00f9986bcdb5ce39f77000` |
| 1024×600, replacement | `c6aa57c886b16ee2e73f37656b343d802528efa3c4376b160f8fe23281266785` | `4ce7ab90eacc7fe2188a6e348ed6aa2407c19175c6e8409c048ce9e7de98a45c` |
| 1024×600, renewed token at same path | `2d22ca38d90d26cfa1524320e1a2ceb5ae537b627465cda16fd87ab1597c93b2` | `4ce7ab90eacc7fe2188a6e348ed6aa2407c19175c6e8409c048ce9e7de98a45c` |

### Import feedback after reopening Media

**Disposition: improve.** In four additional native journeys, Back returned from a refused import and reopening Media triggered a fourth scan. The helper received exactly one import request in each journey. After the new list arrived, the previous refusal appeared below the list without identifying which request it described. Direct inspection confirmed the message at 800×480 with a replacement file and 1024×600 with a renewed token at the same path. The reopened frame hashes are `37bc0f0d6365daa59ce5fec62b69bf776c27ae24b415ca123fd662aaa47cffbc` and `622eb46dc8ddbe835997e24e0c11e54da2f2690619b06348a24cff622b968f2a` respectively.

The host keeps the import result across scans, and the screen displays any retained result without context. Successful import metadata also carries the mounted source and copy digest used when reviewing a local file for controller selection. Preserve this provenance and the outcome of an import that finishes while the operator is away. Verify pending, refusal and success after Back, reopening, and refresh, including replacement at the same path.

The authored screen now labels completed outcomes “Last import failed” or “Last import succeeded”. It still shows the helper’s failure reason or directs the operator to Programs on this Pi after success. An in-flight attempt continues to read “Importing program…” and disables Import. The label is presentation-only, so source and digest metadata stay available for program review.

Eight native journeys exercised both widths, replacement and same-path renewal, and two outcomes. In the four refusal cases the operator waited for the result, went Back, and reopened the screen. In the four synthetic-success cases the operator went Back and reopened while the request was still pending, then observed completion. Each journey sent exactly one request with the current token. The 96 frame traces before completion matched the prior replay, with no failed reads or missing assets. The inspected 800×480 reopened rejection frame has SHA-256 `0a7a057978fbf70002d1b2dbcacb91d4187f60439c77ea9347b509404f6c5e5c`. The 1024×600 reopened pending and completion frames have SHA-256 `102404b792ec0cc1fbb13ae1f1d18f006853e568c9112db5dbfd706c6cacc466` and `0fe20e17a6980ab5d2edac3b58f1c6011b442a63338adb425847c4c604ff306f`. The success fixture only returned metadata. Physical storage remains unverified.

Both named browser catalogue captures matched the previous frame hashes with the revised source. All five compiled packs matched their returned artifact digests and the current source (ni-build receipt `91bd841f7b684c568d074697eaa51722`).
