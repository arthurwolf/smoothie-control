# Z offset

Historical round browser first frame at 360×360 with the synthetic profile (JPEG `8cb9227586f0fc8f7dc7dcbfffea679db34861e1da97d900a479519fdb4b0e5c`). The whole warning and zero draft are readable. The lower scroll marker indicates that Apply sits farther down. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open.

## Browser initial 1280×720 desktop

The historical sidebar layout clips the advisory immediately after “Commit the field and”. No control was activated. [Related current console reproduction](console.md#rebuilt-desktop-reproduction). JPEG SHA-256 `e63127faa165b7546f497d19417b41b9ec038bbafa605c65c7637d895ec50dd7`.

## Matched rebuilt desktop replay

The same disconnected 1280×720 browser replay grows the 990 px advisory from 22.40625 to 44.796875 px. Its complete second line is visible. The footer and sidebar remain in place. No control was activated. [Shared repair and build provenance](console.md#verified-desktop-console-repair).

Before PNG SHA-256 `2ead084f7e4f6b966ff4556ad43497768a13fc7a1d2bbae765c83fc0764236be`. After PNG SHA-256 `0e6b7f23cd0eacb057ac849318a315a33e29838c1a541d490cbeab172f93d921`.

## Disabled accent comparison

The rebuilt disconnected browser frame reports Apply committed Z offset as disabled with the host-authorization reason. It retains the Material Dark accent fill (`#becaff`) and on-accent foreground (`#172450`) at disabled opacity 0.55. The button still dominates the page visually. This is the same engine styling path observed on [Machine SD jobs](../universal-small/jobs.md#rebuilt-empty-and-disconnected-state). The screenshot is the same after PNG recorded above. Apply was left untouched.

The matched disconnected replay from browser bundle receipt `16505e96514e4a00891b05b030a7357c` renders Apply with the Material Dark raised fill (`#282d37`) and regular foreground (`#eef0f6`). Opacity stays at 0.55 and the host-authorization reason remains present. Pixel differences are confined to the Apply button bounds in the 1174×660 CSS-pixel canvas capture. Apply was left untouched. Before PNG SHA-256 `0e6b7f23cd0eacb057ac849318a315a33e29838c1a541d490cbeab172f93d921`. After PNG SHA-256 `9686dda5937a7bca9036aafa2d7984bdca7682b358430eaacaa0a3cc93eb73d2`.

### Historical compact initial viewport

Browser replay JPEG SHA-256 `0a70db73d0184d2f3c10fccda548317421b79c8bd61576a624970311b3bdc3db` for universal-large. The homing and persistence warning, zero draft and Apply action fit above the footer. No control was activated.
