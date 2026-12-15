### Added
- `build_sd_content.py` stages compiled screen packs for every supported board (needs bun; `--no-packs` omits them).
- Compiled screen packs: the panel compiles each screen once, opens it from the pack afterwards, checks sources in the background and reloads a displayed screen after an edit. The packs of up to two linked screens are read ahead.
- The screen compiler can emit an adaptive pack that retains every viewport variant for resizable consumers.
- Browser builds can include trusted adaptive packs for built-in interfaces. Missing or stale packs fall back to the effective screen source, including saved edits.
- Screen packs in the C++ engine (`screen_pack.hpp`, `screen_pack.cpp`, `frame_compose.hpp`): embedded screens and screen frames decoded and composed once for the ESP32 and the Wasm build, with qualification cases and a fuzz run.
