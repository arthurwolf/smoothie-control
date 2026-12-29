# FAV1 — Honest empty Favorites copy
2026-12-26 23:24 CET. **Private candidate verified; ready for review, not deployed.**

Before, both current screen sizes told an operator to add favorites through Setup
when Edit favorites was not visible. After, actual browser renders show
"No favorites. Edit status unknown." The round display now uses two lines instead
of three; the portrait display uses one. Back and Home remain unchanged.
No new controls were added, and no permission, navigation, data or machine action
was changed.

## FAV2 — Actual matched round before/after (360×360 logical)
![Before](out/evidence-before/universal-small-favorites-round-03.png)
![After](out/evidence-after/universal-small-favorites-round-03.png)

Actual 540×540 captures, before SHA e6eb793b20213effa029d78955d01a791d4ec86fda822f34b4aac71a3173eaa5,
after SHA d0125e0aad776f04ea813b131f03877fa32f80f809a408a2422f397dcd911e39.
Independent pixel comparison changed bounding box x142–397,y98–193 only;
all other pixels identical. Full images manually visually inspected, text
readable and no clipping, footer untouched.

## FAV3 — Actual matched portrait before/after (480×800 logical)
![Before](out/evidence-before/printer-favorites-portrait-03.png)
![After](out/evidence-after/printer-favorites-portrait-03.png)

Actual 408×680 captures, before SHA 614029a55c67f6249199362de7d7a789feaa70dd86bbabc9b1a2445ad4ad041b,
after SHA 45eefe98710cf65202ed9f73d9b79ed70ec220e2047c8d80b800a57bd783fb32.
Independent pixel comparison changed bounding box x92–289,y37–50 only;
all other pixels identical. Full images manually inspected, no clipping.

## FAV4 — Actual state regression and provenance
Shared Favorites source before SHA97f92d501c8f721fddeb6f6add6e417eafdc6210285d604cb722c9efe98ad4e2,
candidate afd03fea31517d0de9429958d4f5a93a87b8ebd485eed3e3d364f908a172e9ba.
Exact two empty text bindings only: explicit true "No favorites yet" and Edit
visible; explicit false "No favorites. Cannot edit here." and no Edit; omitted
or null "No favorites. Edit status unknown." and no Edit. Populated list
remains unchanged, no empty message. All 16 new real Wasm matrix tests passed:
4 viewports (240 round, 360 round, 480×800 portrait, 1920×720 wide) × 4 state
inputs, each separately empty/populated = 32 rendered fixture states. Four
existing Favorites tests passed too (20/20 total, 208 assertions).
No test-only fixture favorite activated for the new matrix. Its empty/populated
effects contain no machine_request or setting_write.
Guarded ni-vm build job 84d79ede274c475f9369b18004165bee exit0 44.60s;
receipt e5f1ba4931a72726723b237dedf0575e48f67933e97fd0096081e0143b817bb1.
4392 source inputs/10 returned outputs exact. No repeated native/Wasm build;
same prior verified R5 module bytes and stamps. Actual browser typecheck and
Vite harness build passed. Candidate harness archive
1975216d9f4226c90ee7aada8af3d38e9c1ac51611c0269d8ff87c95e7834c92;
baseline archive bb9b26d26d6b84098a5fb640247c1bcad0c8da6fd1a2078771a6eae4473cb732.

Paired actual browser job 9b0c7658e5bd4a31b493de3510909392 exit0 63.8438s,
receipt 4632eac6b99f9a0deb2801e46c788a8a397cd839493765f1d84e9ff7d02c325f.
123 exact source inputs and 44 exact returned files independently verified;
remote cleanup true, modified_source_paths empty.
4/4 genuine before/after journeys complete back home, 32 journey screenshots,
4 setup screenshots, 4 real videos, 67 allowlisted mock observation queries,
zero unexpected requests, errors or network refusals. Identical synthetic
read-only host setup and exact current route proofs (24 arm-specific edges).
No physical machine, preference write, favorite execution or external traffic.
Actual browser exercised unavailable/unknown UI only; explicit true/false and
small-round 240 and wide sizes require separate actual visual proof if needed,
though their pure Wasm states passed. No live source or golden promotion.

Evidence: out/evidence-before and out/evidence-after; complete results.json
and four recordings. Private stage only, original previous artifacts unchanged.
