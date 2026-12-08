# Printer demo — Z offset

Reviewed the initial 172×640 rectangular frame of `demos/3d-printer/z-offset.yaml` with the historical Linux headless renderer and regenerated demo content. The [shared scroll repair](compact-scroll-instruction.md) records the exact capture route and renderer provenance. Scene PNG SHA-256: `35edf05d84ca7ffcac987abef115c0d3fb3ef0cfb0dc552d197406752430d1bc`.

The editable value touches the upper-left border. The instructions and Bed leveling action fit.

This is a native software preview of the geometry. Browser, current native build, alternate sizes, live states and physical input remain pending.

## Initial 256×144 native software frame

The editor fits. The help beneath it is clipped at the scroll edge. The common demo advisory line is vertically clipped in this historical native renderer. Back and Home remain visually available. Scene PNG SHA-256: `78ea3fc784a69fa91c6c3bb877e45ac6840235de118cc020c1c1741a8884eaa3`.

## Local edit and return

The bundled demo's Live Z offset editor now preserves the last committed value when an operator cancels a subsequent draft. The canonical demo author binds the editor to screen-local state and generates the shared adaptive roots. Simulated keyboard replay through the authored Tune route covered all 20 profiles with the bundled engine. Before the fix, committing −0.7 mm and canceling a second edit reset the field to 0 mm in every profile. After regeneration, all 20 retained −0.7 mm, stayed on Live Z offset when canceling the draft and returned to Tune on the next Back. No machine or plugin activity was emitted. Current native application and physical input verification remain open.

## Touch scrolling and Bed leveling route

Bundled-engine replay confirmed the editor and Bed leveling action were both fully visible on entry in 18 of 20 display presets. At 256×144 and 640×172, continuous touch scrolling exposed both controls in full while Back and Home held their positions. A simulated touch at the visible Bed leveling action opened Leveling in all 20 profiles without issuing machine or plugin activity. The authored Leveling Back action went to Prepare in all 20 profiles, losing the Live Z offset caller. A keyboard Back at the direct Tune-entry fixture also reported no previous screen after the replacement transition. Keep continuous scrolling for the tested geometry. The return route needs caller-aware verification and repair from both Tune and Prepare. These are scene and interaction results using synthetic measurement, with host paint and physical input still open.

The demo author now opens Bed leveling from Live Z offset, Prepare and Settings with history and uses that history for the destination’s Back button. The regenerated layouts passed 60 simulated touch-entry and Back journeys across all three callers and all 20 profiles. Each restored its caller and the Bed leveling control’s previous viewport position. Live Z offset also retained the committed −0.7 mm value in all 20 cases. No machine or plugin activity was emitted. This checks the direct Bed leveling return; routes through individual leveling corners and the mesh retain their separate qualification.

The [Tune return replay](tune.md#running-print-and-home-return-paths) verifies this screen’s part in the running-print adjustment workflow across 20 display profiles in the bundled engine.
