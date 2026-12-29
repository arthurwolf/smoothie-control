# Raspberry Pi machine-action candidates

Static YAML scan on 2026-12-24. The table lists every scanned file containing a literal `machine_request`, its full source SHA-256, and the request kinds and occurrence counts. Counts include responsive variants. Files in the scan with no literal request are not listed. This is a candidate inventory: navigation, aliases, runtime availability, capabilities, authorization, feedback, plugins, and controller support still require separate tracing.

| Source | SHA-256 at scan | Request kinds (authored occurrences) |
| --- | --- | --- |
| `examples/interface-sets/cnc/coordinate-g59-1.yaml` | `741c3f485060c1e899b9cb53e3314c0ee75268f49cf4fd555a27ee8cbbb2d086` | set_work_offset: 7 |
| `examples/interface-sets/cnc/coordinate-g59-2.yaml` | `267431525f8204d974e7b95160f643f6083af7a63e2deb77d3133ad6edae31c0` | set_work_offset: 7 |
| `examples/interface-sets/cnc/coordinate-g59-3.yaml` | `dba70f51d7bce1c09ce3a8df045926671779b711971f31cd43a08fabbb7a7c33` | set_work_offset: 7 |
| `examples/interface-sets/cnc/fans.yaml` | `7aeac2d091de44e629b9971dfa485fa78fa81c48a4dc11a49bb83e628e30eacd` | set_output: 4 |
| `examples/interface-sets/cnc/file-actions.yaml` | `bd464d5a759fb1fb6e6fa230d135e55dc6728ed87e1dd6c6b5da64ea37c09c04` | job_delete: 7, job_move: 7 |
| `examples/interface-sets/cnc/job-review.yaml` | `a1fc1866e8435e36ba1f8d9162a5f1fc954b134f05c13b3a37fbb5895106e9c4` | job_start: 8, refresh_status: 8 |
| `examples/interface-sets/cnc/job.yaml` | `ffeba8cf48ccf01bb347a102c9fc519d9b2756ce082b0978c4ca77d37f3d1e9d` | job_pause: 7, job_resume: 7, refresh_status: 14 |
| `examples/interface-sets/cnc/run-cnc.yaml` | `b0dc404a856f29d9ff2b9fc7aabf12985cd253edab59c597c70a2377aafcb723` | job_pause: 14, job_resume: 7, refresh_status: 14 |
| `examples/interface-sets/cnc/switches.yaml` | `c6e5f5a649925e95cbacbdd779c199a75150a367ae094c69665f3a1df637c77a` | set_output: 4 |
| `examples/interface-sets/cnc/zero-g59-1.yaml` | `380b513e18237762ca3e772d7dba02a69b24c0eff12db9ba773cf04f3f333d8c` | set_work_offset: 21 |
| `examples/interface-sets/cnc/zero-g59-2.yaml` | `a4520be0b8856b9869256e1d0f9ddf2f286225d506fa15e778f7d51d5dac2c9d` | set_work_offset: 21 |
| `examples/interface-sets/cnc/zero-g59-3.yaml` | `dc7e7a33941ca23b1c96f47c3d6f8db84d764f28206547d793d5578620624cdb` | set_work_offset: 21 |
| `examples/interface-sets/laser/coordinate-g59-1.yaml` | `532fdf971674dd33c75cb80296bfc94d947bf0460bb75bb3ec7ddaa7ec4b6f9f` | set_work_offset: 7 |
| `examples/interface-sets/laser/coordinate-g59-2.yaml` | `a6150508c27dd9a15cf13484ef7fe30621f93b2f17ebd119eab32f9a5b36fe3d` | set_work_offset: 7 |
| `examples/interface-sets/laser/coordinate-g59-3.yaml` | `ae897e5b4d892be0a1a6ab38131b01b2c1a95b7340d6510f9e7c17a239558bb0` | set_work_offset: 7 |
| `examples/interface-sets/laser/fans.yaml` | `e842fa46f71d4ad36e4fb3eaed022f55424c180240b84b3e00723511087db48a` | set_output: 4 |
| `examples/interface-sets/laser/file-actions.yaml` | `0b2240f8921fabab0a2828a9d2fe61883ccee475a916f6390ba652eddb41a5c1` | job_delete: 7, job_move: 7 |
| `examples/interface-sets/laser/job-review.yaml` | `b7c23dca1e380fd3cbcfec09513a3ca25220794e9b8fb8991b54158664fb4d9b` | job_start: 8, refresh_status: 8 |
| `examples/interface-sets/laser/job.yaml` | `d21a575f82d8ae11c4a15bd18514b1754e595885d3fbf0b092a949844707d905` | job_pause: 7, job_resume: 7, refresh_status: 14 |
| `examples/interface-sets/laser/override-adjust.yaml` | `ace73051b301413ac2fb77dbfe33fbb568fba8f6405770708bcdeab5ff0d895c` | set_override: 21 |
| `examples/interface-sets/laser/override-overview.yaml` | `a98fc89e409beee201f3ac1dc77fbfd2891b2b024c9bf3f5d0ed93fd5a04c896` | set_override: 98 |
| `examples/interface-sets/laser/run-laser.yaml` | `fe65a0b7e2410756588d69a3a2a1d233b170d9bbfde876f548221402fe02e65b` | job_pause: 14, job_resume: 7, refresh_status: 14 |
| `examples/interface-sets/laser/switches.yaml` | `69fb0a43e513ad8b95afe3a5f1a3439c906293b241bc3e78fe4808c54764611f` | set_output: 4 |
| `examples/interface-sets/laser/zero-g59-1.yaml` | `a898e2e34f2c65e54c04021426cdfcd56c87a3f8fdb0290581eda83ea6e66bea` | set_work_offset: 21 |
| `examples/interface-sets/laser/zero-g59-2.yaml` | `9b5a2dc133e5b1f6d275c753f6e1052cf002a7a549b075c17e91c694799ad7d5` | set_work_offset: 21 |
| `examples/interface-sets/laser/zero-g59-3.yaml` | `d2e9caef6b1c9e916e121bc1515246641f81ebfb8840361e66a7b3e2cfefa699` | set_work_offset: 21 |
| `examples/interface-sets/printer/coordinate-g59-1.yaml` | `87bbf5e17ac76d1c831b1181bf9a1ebfea31539b756a20c67ee9db76789cb5c0` | set_work_offset: 7 |
| `examples/interface-sets/printer/coordinate-g59-2.yaml` | `6ae72d6be7bd0931b6d2527ea8307ab999dbf644ab04433ad7961f7db9c281a7` | set_work_offset: 7 |
| `examples/interface-sets/printer/coordinate-g59-3.yaml` | `da02faa30fe0a2e3e038483ef2d7d9c53f8be88e6efb47b747265ee696e1a72a` | set_work_offset: 7 |
| `examples/interface-sets/printer/fans.yaml` | `9e74c9de3e7623023ac8719e8f7a52c954dd05de14d0f4b6fd14066c0dfb9912` | set_output: 4 |
| `examples/interface-sets/printer/file-actions.yaml` | `51857d5324a3ca3b5d64a14804610c7088ad0c53fe8276b486751f34c2b96b41` | job_delete: 7, job_move: 7 |
| `examples/interface-sets/printer/job-review.yaml` | `63388a763449524b703c05b54006f4f934e606f5da932327ac34a1eea0ef30c7` | job_start: 8, refresh_status: 8 |
| `examples/interface-sets/printer/job.yaml` | `fdb86610af868729a62f41bde5c34bcfdb9825d39aa9a036e8d06db4bd00e1af` | job_pause: 7, job_resume: 7, refresh_status: 14 |
| `examples/interface-sets/printer/run-printer.yaml` | `7f91f2dbc3617c53fe3034b619e839003729e89fdfaa7e2324be720ab4039cf5` | job_pause: 14, job_resume: 7, refresh_status: 14 |
| `examples/interface-sets/printer/switches.yaml` | `9477fa2e89e7d9de532e76ba90ad183d8704dae86231217a73dc3d88e422461b` | set_output: 4 |
| `examples/interface-sets/printer/zero-g59-1.yaml` | `e93b352dd6fbec90185d2d1b39dbeffb1666732337619a12707a552be034675e` | set_work_offset: 21 |
| `examples/interface-sets/printer/zero-g59-2.yaml` | `9375a15845052d778b2e926341337f9ca749328227ee14dc6dd3d4fef92becd1` | set_work_offset: 21 |
| `examples/interface-sets/printer/zero-g59-3.yaml` | `4d818a6320f07799c1c905c874aca2b3382662e5cba7171e33f080e550e98c97` | set_work_offset: 21 |
| `examples/shared-screens/machine-v1/common/absolute-move.yaml` | `8d1272c3e83e27bf219ccbdbe80c211d2802a381530c5d4d8d1b3237d789f1dc` | move_absolute_xy: 8 |
| `examples/shared-screens/machine-v1/common/babystep.yaml` | `e2e75910e287d21ccf1bb6d793df41ee517230ebc14e9109485f5191dde4e6d9` | set_babystep: 14 |
| `examples/shared-screens/machine-v1/common/cancel-confirm.yaml` | `679480818e8f1521e2e2fb7eaa2a0e0fe4013a4c9f6d2b7584825a8525ce4498` | job_cancel: 8 |
| `examples/shared-screens/machine-v1/common/connection-alt.yaml` | `6b59494bc4ff3397ea8d20fb4c3ff3b030d8aadd7ce4767a0346246812020620` | query: 10, refresh_status: 10 |
| `examples/shared-screens/machine-v1/common/connection.yaml` | `b3ac47fea753d78acc7f1debd194beed18c288413bf3959628a293b2e7f3f9d9` | query: 10, refresh_status: 10 |
| `examples/shared-screens/machine-v1/common/filament.yaml` | `9c7773894fd9995bfef4fb41b8ef89c9186b62ae549284bc79126710002b7da3` | jog: 28, query: 7 |
| `examples/shared-screens/machine-v1/common/homing.yaml` | `0a50fbc0c87b7051a86aa544527e448f2dddfa14efef6168bbb645c262723620` | home: 48, query: 8 |
| `examples/shared-screens/machine-v1/common/job-review.yaml` | `0b1bc228d7bcc25c1738bbe0a6aaebfe01c665ffae53ed6e4e1ca6b8244a8572` | job_start: 8, refresh_status: 8 |
| `examples/shared-screens/machine-v1/common/job.yaml` | `23800ad4029c624f336bd886c2f2a821133c766ae8d04023622f665cb45cc682` | job_pause: 7, job_resume: 7, refresh_status: 14 |
| `examples/shared-screens/machine-v1/common/probe.yaml` | `76f2e904107e6ce4b26fb2f912dad3c22b16aa8fe12ad71c1bed4ba61883a1b9` | refresh_status: 7 |
| `examples/shared-screens/machine-v1/common/spindle-alt.yaml` | `dada4c19feb99368905f25cf75ae9a3dc4afcb6807b6cba9c4191b7b660b44af` | set_output: 88 |
| `examples/shared-screens/machine-v1/common/spindle.yaml` | `9e8a432a00d3c8e41e70d5f32ec27e8291e6c76618e42f517ff79526b2e6ad82` | set_output: 88 |
| `examples/shared-screens/machine-v1/common/status.yaml` | `a74d8c1f80e286712f282b6e91589e8adcf72a2256959cc9cbfd4bd9fe98cdb1` | refresh_status: 7 |
| `examples/shared-screens/machine-v1/common/stop.yaml` | `b5064a61917b5fc66b61c7d75cbbd4e24e34d44f0966b86b2b1969f86592bcf1` | stop: 8 |
| `examples/shared-screens/machine-v1/common/z-offset-alt.yaml` | `08cdc350aece726fce842b76a236c5cb7052c8b82146795f585e846f9a7f0dbe` | set_z_offset: 8 |
| `examples/shared-screens/machine-v1/common/z-offset.yaml` | `374e268c0b5469be22ced58d8388404d627a243a2371b4428bc005fa391cfe83` | set_z_offset: 8 |
| `examples/shared-screens/machine-v1/common/zero-confirm.yaml` | `0cfe4f4c5d0bfc331795ae63134feeb791d4bb84555da4c2bf8057f6352e74ea` | set_work_offset: 24 |
| `examples/shared-screens/machine-v1/connection/console.yaml` | `5ca2037dd88eb7289ea67c0daa32145ad13aee005203fde42227bdd275b481b0` | console_command: 7 |
| `examples/shared-screens/machine-v1/connection/discovery.yaml` | `25cdd38d411f64c3a98cc584269e80958a496a67b678a38d31254777f90106f9` | query: 8 |
| `examples/shared-screens/machine-v1/connection/review.yaml` | `720f294f2e7df3e396290bff69154031886f229d7787f98b5ec99e2fef6ec213` | refresh_status: 10 |
| `examples/shared-screens/machine-v1/diagnostics/alarms.yaml` | `9eb85d8d287fa5236b25ae1e62abda0f59c03f97929367aa3f3f3339d3889925` | refresh_status: 7 |
| `examples/shared-screens/machine-v1/diagnostics/overview.yaml` | `601480596f767b26d2f3aee83e8fbdffc9864ed33af22d721ee15721983093a5` | refresh_status: 8 |
| `examples/shared-screens/machine-v1/information/live-inputs.yaml` | `3339a0a479e2bdf6d75489d1df9cc6123579a1accfb49e322fa569e9244c83c2` | refresh_status: 8 |
| `examples/shared-screens/machine-v1/information/live-job-time.yaml` | `f1865054eb3bbea44f651faa8d5e6f6a88623942eecfd00787cbbbfaa9366cbd` | refresh_status: 7 |
| `examples/shared-screens/machine-v1/information/live-power.yaml` | `06482ce7b50858a492d351514a3f2a5c118750e49360c2d0a941102e77b5ff3a` | refresh_status: 8 |
| `examples/shared-screens/machine-v1/information/observe-axis.yaml` | `2d41a275046da9f901e4189f7fc780fb2efe007cc8507ec20a19fe07edd881c5` | query: 1, refresh_status: 6 |
| `examples/shared-screens/machine-v1/jobs/controller-files.yaml` | `03c96770899c9425402a7a49f33833e91a893047e7690fa8319e4752de1f12c5` | job_list: 29, job_select: 14 |
| `examples/shared-screens/machine-v1/jobs/file-browser.yaml` | `311f91702f4ac0a9a6b36c735c2e9a778812ed04cfb5947a49bf770e2bf2bf0d` | job_list: 29, job_select: 14 |
| `examples/shared-screens/machine-v1/jobs/recovery.yaml` | `1425467e4f1c1b13b017cfe4c34e2e002689f81b61add143b1e16ccab5bc23a1` | refresh_status: 8 |
| `examples/shared-screens/machine-v1/motion/axis-info.yaml` | `dfa5ea2fbd548a957baae2b160f1c46efa59f58917632e2422fc94b529c6312b` | refresh_status: 7 |
| `examples/shared-screens/machine-v1/motion/coordinate-system.yaml` | `0047b8eb7ae39abe7ba9f4789647fd8a64152a7f1fbb97f4a4fe7345984f6684` | set_work_offset: 42 |
| `examples/shared-screens/machine-v1/motion/jog-axis.yaml` | `e7ffe8eb94dd383be0c93957bb2e75d5d970132a9fafb3774256804827eea63c` | jog: 24 |
| `examples/shared-screens/machine-v1/motion/move-axis.yaml` | `63c85ccf3506d6ab343eae09d084e1d09a1edda9e85767e6a74799d4d50c94e1` | jog: 60 |
| `examples/shared-screens/machine-v1/motion/tool-detail.yaml` | `98987f346c72cd05587f14ed5b8f31c0b35eaa1d209bd7fe46e9a8b400f14b86` | set_tool: 32 |
| `examples/shared-screens/machine-v1/motion/tools.yaml` | `82b0f885e03d5f641b9af899780ea096a63902fd4119a8c486a5569f3669f3e5` | set_tool: 8 |
| `examples/shared-screens/machine-v1/motion/work-offset.yaml` | `df597336284580485bfee54aed3b5282d54cd955df83ba1edeecce2e4348f231` | set_work_offset: 63 |
| `examples/shared-screens/machine-v1/motion/zero-work-origin.yaml` | `03e3213e0af22fb0180604fe1f5d14514a35272651f74ac5c6609e8af1802b2a` | set_work_offset: 108 |
| `examples/shared-screens/machine-v1/outputs/fan.yaml` | `9ea774f6a67be60626bb73208a92fd44ea95cf7ed5e17725e36032568f988ef9` | set_output: 30 |
| `examples/shared-screens/machine-v1/outputs/with-extruder/heater-presets.yaml` | `d5710a674aeb010c9c2405838ef797b4bd9fd840af3bda1d8b799f53667fd6fd` | set_output: 72 |
| `examples/shared-screens/machine-v1/outputs/with-extruder/output-setpoint.yaml` | `e632b4484564dddb59a101dfb5239163f685b753de2b4328ca8075ac4582b651` | set_output: 50 |
| `examples/shared-screens/machine-v1/outputs/without-extruder/heater-presets.yaml` | `a37839502c351d5ef492f8e929737d7dcfa04ba39b2a728c22836d9180e12585` | set_output: 72 |
| `examples/shared-screens/machine-v1/outputs/without-extruder/output-setpoint.yaml` | `729285b95cfc0bca3faee191f98b7bd5efb915d3b6bf65ced15fe591fd093d4f` | set_output: 50 |
| `examples/shared-screens/machine-v1/overrides/with-extruder/override-adjust.yaml` | `36ce9d1841884ce7a691a5a17ec3de2bf5a784cf07f304a193c575f11c3199e6` | set_override: 21 |
| `examples/shared-screens/machine-v1/overrides/with-extruder/override-overview.yaml` | `897b43f9a0758030ae8f4b55528dd159a65e5c006555d7d23730bfb881ba4f67` | set_override: 98 |
| `examples/shared-screens/machine-v1/overrides/without-extruder/override-adjust.yaml` | `b8115dd35246302651d1697fdc0d47efab36c6165306a4722a9a386f7b0151b4` | set_override: 21 |
| `examples/shared-screens/machine-v1/overrides/without-extruder/override-overview.yaml` | `a64e1bba4fdb1554f12d94dffbce78fd2c54ed30a801986e05b8a8ed23a28098` | set_override: 98 |
| `examples/shared-screens/machine-v1/printing/playback.yaml` | `df3946174c600ef23dc080ba0253ef51ed06ba0fde76e50cb68475ef08f87e6b` | job_pause: 14, job_resume: 7, refresh_status: 14 |
| `examples/shared-screens/machine-v1/probing/fit_probe.yaml` | `ec4ad4391c02763d55e0666fa29694bb9e96bbbaf1eb0aae38626d8cacabfcc7` | probe_cycle: 3, stop: 1 |
| `examples/shared-screens/machine-v1/probing/review.yaml` | `2d7e318cab43b47f0fbd420a78dcad50c61553f743a3fe59adfc3928b3507f4f` | probe_cycle: 5, stop: 1 |

The scan parsed 414 files and found 2182 literal requests; 0 files failed to parse.
