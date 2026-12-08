# Laser and Lathe browser corpus

The initial ni-build browser attempt (dispatcher job `ed5167a76d1147f9b63d966f3948084f`) was terminated during snapshot preparation and returned no captures. The isolated replay used the existing built browser qualification harness, selected Laser and Lathe, and walked their reported package graphs with a synthetic loopback controller. It retained 1,191 settled frames. A targeted replay waited for zero pending runtime operations to recover the 15 remaining rows from the same bundle.

Both families returned 201 scenes at each of the 256×144 compact, 360×360 round and 1280×720 desktop settings. Readback confirmed all 1,206 JPEG hashes, and every runtime destination matched its authored route or resolved alias. The fixture represents an operating preview with capability flags. Visual review, theme changes, active controls, hardware and alternate states are separate.

Each family has initial visual review for 44 compact routes, 24 round routes, and 12 desktop routes. The [Laser inventory](laser.md) and [Lathe inventory](lathe.md) point to their notes. The remaining frames at all three sizes are queued for visual inspection.

Exact JPEG deduplication yields 163 compact, 166 round and 156 desktop frames for Laser. Lathe has 149 compact, 155 round and 149 desktop. The two families share 23 exact compact images, one round image and two desktop images. Keep each route and state row even when it points to the same frame.

Exact JPEG equality provided 61 additional route/geometry reviews in Laser and 81 in Lathe from directly inspected frames. Each reuse links from the receiving route to its inspected image evidence. The links apply to the captured initial view only.
