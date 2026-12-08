# Homing

Source is `examples/interface-sets/lathe/homing.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `83b03e6bddb663b16b65b6f767bcb0ea3bd78db7650271553160317ac49b80ab`). The historical title abbreviates Reference / home. The motion caution and X/Z controls fit. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open.

Historical compact Lathe browser replay JPEG SHA-256 `d0e1ef070fc21c556ae29c34521b9a2d5d30c83bea048eaf6196e08f666854e1`. The travel-clearance warning and both home actions fit above the footer.

Historical desktop Lathe browser replay JPEG SHA-256 `87244c6c77ce251aa3bb7bc3cefd24c9849a22ec6da5f5878233627517126556`. The travel warning and both homing actions fit.

The [current Reference axes review](../inventory/motion-workflow.md#reference-axes) records simulated request delivery and the retained reported reference.

## Current compact and round browser capture disposition

Both retained Chromium images and the authored source match the connected-idle catalogue at 256×144 and 360×360 round. Improve the standard round initial view. “Reference axes” breaks inside Reference and “Refresh” breaks inside the footer button. The round rendering also shows only “X reference”, “Y reference” and “Z reference” where the compact capture explicitly reads “reference unknown” for each axis. Verify the source readback and the round text clips before deciding the wording and layout. The compact view keeps the three unknown states and travel warning visible.

Source inspection confirmed that the shared author supplies the full “reference unknown” string in the affected state, including in the round root. The shortened paint therefore loses state information in layout. The generator should keep that status readable alongside each Home control, with the original state bindings and action guards verified across all shared consumers.

The shared full-size root now gives the Reference axes heading and footer labels compact one-line treatment where space allows. The heading can still wrap between words. The axis rows use the heading for context and show short, distinct unknown, referenced and unreferenced labels. Retained Lathe pixels confirmed the heading, footer, and visible reference readbacks in Exact chord, Safe square, Corner floats ×1 and ×4. Safe square scrolls the third row into view. Wider family, renderer and state checks remain open.

The six-mode Chromium pilot on the regenerated Lathe screen passed the complete heading, all three footer labels and the first two unknown readbacks at 360×360. The corrected verifier checks the text glyph range inside its own box and the engine clip. The other interfaces and five-target packs are in qualification.

The connected-idle catalogue refresh verified 22 compact and standard-round images across all eleven interface families. Ten frame hashes changed. The full digest audit found zero stale entries. The five-target ni-build return verified all 55 Reference axes packs against current source and artifact hashes (receipt `029395d9c66a43e1b2af0612f508b05b`).

The first all-family replay passed 60 of 66 cases. All six remaining cases used Universal Small’s compact root. Its 360 px capture split Refresh and clipped unknown from the axis readback. The generator now applies the same shorter readback wording and one-line footer policy to non-micro compact roots as well. This needs a new targeted replay and source-matched capture and pack refresh.

The Universal Small retry restored the axis readbacks, but Fractal depths one and two still clipped footer captions. The first depth also split the heading. The non-micro compact layout now removes the heading icon, increases the top inset and lifts the footer into a wider chord. The revised geometry still needs a rendered replay.

The current Universal Small source passed all six 360×360 round modes after the inset change. Chromium verified the full heading, the first two unknown readbacks and all three footer captions. Source digests match all six returned cases.

The latest inset revision matched all 55 ni-build packs across five targets (receipt `17a26fe9a7be4aa5983ec9f7a2415826`). The 22-frame compact and standard-round catalogue refresh verified the current sources and image digests, with one changed frame hash. The all-family, six-mode replay remains in progress.

The final 360×360 all-family Chromium replay passed all 66 Exact chord, Safe square and Corner floats cases. The full heading, the first two unknown readbacks and all three rendered footer captions met the replay checks. Source and image digests matched each case. Other machine states and physical panel acceptance remain separately scoped.
