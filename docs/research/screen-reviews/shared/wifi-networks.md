# Shared Wi-Fi networks

## Focus and scan states on short displays

The shared and demo lists both used 112 px result rows in their short layout. At 256×144, the last focused row exposed 52 px in the shared list and 54 px in the demo. At 640×172 it exposed 80 px and 82 px. The shared authoring path now sets 48 px rows in the short layout so focus can reveal a complete result. The taller layouts retain their own sizing.

The engine replay passed all ten list and geometry combinations across both routes at 256×144, 640×172, 360×360 round, 172×640 and 800×480. It checked the disabled Rescan control while scanning, suppression of stale rows on scan failure, the empty-result message, focus and full reveal of result 16, selection of the exact network, and Back to the launcher. No machine request was issued. A Chromium fixture used the revised production row geometry and Wi-Fi icon with a 32-byte caption, signal strength and security marker. All text remained visible in both lists at 256×144 and 800×480.

The remote compiler passed five command-line tests and generated all ten replacement packs for both lists across Adaptive and the four board targets. The ni-build receipt `632f5ceb22974ce6b4c2f9bf0bd79d6e` records exit zero, and the dispatcher reported verified cleanup.

Historical initial browser replay of `shared/device-v1/responsive/wifi-networks.yaml` through the CNC mount in the default theme. The [capture matrix](../cnc/browser-capture-matrix-2.md) records the original scene hashes at 256×144, 360×360 round and 1280×720.

The seeded network names and strengths are readable where visible. Compact exposes Rescan and the first list card starts below it. At 1280×720 the legacy indicator overlays the next network near the footer. Check empty and scan-error states and keyboard navigation.

Additional themes, native captures and physical input remain open.

### Historical Marlin round mount

360×360 engine viewport. Rescan, the first synthetic secured network and its signal rating fit. More rows are below the scroll edge. Exact JPEG SHA-256 `df8007cfa5567ed5c91a8848bac9a22175f3d94d0bda870842a92580f25fdd86` for marlin. No control was activated.

### Historical Plotter round mount

360×360 browser viewport. Rescan and the first secured synthetic network fit. Back remains visible. Exact JPEG SHA-256 `0b3fb815b6d80206e35bbe1e3071e0aa26ad2e65096d9691ea377be3cd301685` for plotter. No control was activated.

### Historical Prusa round initial viewport follow-up

360×360 browser viewport. Rescan, the first secured test network with its signal rating, and Back fit. Exact JPEG SHA-256 `966a62f6e01d385139a19a14624d5cdea25daf89488d1a2fe88b28ac05255282` for prusa. No control was activated.

### Historical Smoothieware GLCD round follow-up

360×360 browser viewport. The secured test network, signal rating, Rescan and Back fit. More network rows continue below the scroll edge. Exact JPEG SHA-256 `16247be17f84232b80e467353f92ef1fee98aac9c851f024e081083706bb8c04` for smoothie-glcd. No control was activated.

### Historical Universal Small round initial viewport

Browser replay JPEG SHA-256 `05a9e1f558fa3354b9980b32e3bbf494936699d23e432d741724d4eb274158a7` for universal-small. Rescan, the synthetic secured Workshop WiFi at −48 dBm and Back fit. The scroll cue indicates more rows. No control was activated.

### Historical Universal Large round initial viewport

Browser replay JPEG SHA-256 `85f6ed87002d68b23e15c14e78468124d0d3c0ad2f9dfff27dcf9670e611e2f8` for universal-large. Rescan and the secured synthetic Workshop WiFi result fit. Additional results are below the scroll edge. No control was activated.

### Historical compact device viewport

Browser replay JPEG SHA-256 `ba3c0792a9c9eec4c04e83439857231b8fc2e9fd269cc13ed73b1ebbe581f42c` for universal-large. The secured-network legend and Rescan fit above the scroll cue. Network results start below the initial viewport. Back stays visible. No control was activated.

### Historical desktop initial viewport

Browser replay JPEG SHA-256 `159dfbb9533430731a72ccfb9e504f1f288180d55a48b49d345650bbfe3e5355` for marlin. The secured-network legend, Rescan and five network rows fit. The rows occupy the left portion of the desktop list. The scroll cue signals further content and Back stays visible. No control was activated.

### Historical desktop initial viewport

Browser replay JPEG SHA-256 `c6249bbf2ac147ad3233e6b6e460d83d8bce2efa886a3aafb0e3da93eed9ee3e` for plotter. The secured-network legend, Rescan and five network rows fit. The rows occupy the left portion of the desktop list. The scroll cue signals further content and Back stays visible. No control was activated.

### Historical desktop initial viewport

Browser replay JPEG SHA-256 `bbca0dfd18d76dfb1b1151424cf7829a48f081873ccb8a04cdfa1576cd15e531` for prusa. The secured-network legend, Rescan and five network rows fit. The rows occupy the left portion of the desktop list. The scroll cue signals further content and Back stays visible. No control was activated.

### Historical desktop initial viewport

Browser replay JPEG SHA-256 `23a5a84e0cbc024c9f7e0e22659b67ed445b5909ddce0b7b72cb9d8b7480a699` for smoothie-glcd. The secured-network legend, Rescan and five network rows fit. The rows occupy the left portion of the desktop list. The scroll cue signals further content and Back stays visible. No control was activated.

### Historical desktop initial viewport

Browser replay JPEG SHA-256 `a6b89f2a5602280ba9fc66738f290055f825054c917e7e5943e839a141db7a77` for universal-large. The secured-network legend, Rescan and five network rows fit. The rows occupy the left portion of the desktop list. The scroll cue signals further content and Back stays visible. No control was activated.

### Historical desktop initial viewport

Browser replay JPEG SHA-256 `8a8c349ff9603c7f3027464482935c6594e8a56d05460531497d8f9594d0614d` for universal-small. The secured-network legend, Rescan and five network rows fit. The rows occupy the left portion of the desktop list. The scroll cue signals further content and Back stays visible. No control was activated.

### Historical compact initial viewport

Browser replay JPEG SHA-256 `d5a3aa9eca07a66d40fa23b565a17910367b8491a7229968c6e3dd452b465291` for marlin. The secured-network legend, Rescan and fixed Back are readable. The list area starts below Rescan at the scroll edge. No control was activated.

### Historical compact initial viewport

Browser replay JPEG SHA-256 `778bf74c4a7f76d1735120278731e16f728d7f68f5e5f941afbfb296d112ffba` for plotter. The secured-network legend, Rescan and fixed Back are readable. The list area starts below Rescan at the scroll edge. No control was activated.

### Historical compact initial viewport

Browser replay JPEG SHA-256 `bf6610199976e003ba907bd5780e20898ae39107d9c089d00676e71e961f5484` for prusa. The secured-network legend, Rescan and fixed Back are readable. The list area starts below Rescan at the scroll edge. No control was activated.

### Historical compact initial viewport

Browser replay JPEG SHA-256 `e15d9dd03b2faa112ab82d6f5f8244f3f469b503b2e3b43700dc881179b0aa20` for smoothie-glcd. The secured-network legend, Rescan and fixed Back are readable. The list area starts below Rescan at the scroll edge. No control was activated.

### Historical compact initial viewport

Browser replay JPEG SHA-256 `76cf19bdde96236b8c10bea754837bf15612eced94e3fd5ba87af704a57ca3ec` for universal-small. The secured-network legend, Rescan and fixed Back are readable. The list area starts below Rescan at the scroll edge. No control was activated.

Historical 144p browser replay JPEG SHA-256 `76cf19bdde96236b8c10bea754837bf15612eced94e3fd5ba87af704a57ca3ec` for laser. The initial viewport is byte-identical to the frame documented in an observation in this note. Interaction is tracked separately.

Historical round Laser browser replay JPEG SHA-256 `ed36cdb8deea577033002807ae0859124fce1c2a04dd72ca06e7934a81fb93e5`. The secured-network legend, Rescan, one sample network and Back are visible.

Historical desktop Laser browser replay JPEG SHA-256 `8a7757b8ec6f9e972910d28bb1999ab2e98c3d65020c302bf4ef2a8d7860185e`. Rescan, five sample networks and fixed Back are visible.

Historical compact Lathe browser replay JPEG SHA-256 `401a5b313eb72efe60ffbe59203f022065e9a5f46c2a5d42f47bb4fc7790864b`. The legend, Rescan and fixed Back fit.

Historical round Lathe browser replay JPEG SHA-256 `256d85531d5c94601ac33c1bf1fbc490cfc837f84efa352d62c2f680861367cd`. The legend, Rescan, one sample network and Back fit.

Historical desktop Lathe browser replay JPEG SHA-256 `db2922fd998c259d48f1cf340d9de44dabce4150febd4628b0e8b51b751a79f7`. Rescan, five sample networks and fixed Back fit.

Historical compact Printer browser replay JPEG SHA-256 `0bb7ec3f0787b7878c292ccacaa57e3098e8bc42cd5aa283605b3e49c349a587`. The legend, Rescan and Back fit.

Historical round Printer browser replay JPEG SHA-256 `be4e823357c1a32b19cbb77477442e16171be35a76ab777b34291e4639252bf1`. The legend, Rescan and one sample network fit.

Historical desktop Printer browser replay JPEG SHA-256 `a883d0b68f98d4ef75c55514d653fcc1437ebcce692847249252f38622d38595`. The legend, Rescan and five sample entries fit above Back.

Historical compact Universal browser replay JPEG SHA-256 `3fa6a34a09d3d767b726fb2556804bdcb7fc37986f17de25888de84a7d0636cc`. Secured legend, Rescan and Back fit.

Historical round Universal browser replay JPEG SHA-256 `d66b119eab9e738c12dfbf74adb876775c9792bfe447c7303737c9ad1d2428f3`. Secured legend, Rescan, sample result and Back fit.

Historical desktop Universal browser replay JPEG SHA-256 `7e1fa11b2f57cdae655214f5f1f8326dc5c7cde2e1d5b2d00235e0b5348fef6d`. Security legend and five network results fit above Back; scroll cue marks more.

The current shared browser suite verifies all five authored list roots with sparse results in both scan states. Rescan is disabled and stale rows are hidden while scanning. The completed scan preserves both populated slots in order. The long-bar Wi-Fi checks also verify the intended order, with enable and scan ahead of manual credentials, and retain the width, overlap and focus assertions. The complete browser suite passed all 407 tests through ni-build receipt `f30eba44c28f4fe1aac4e179d16db63f`.
