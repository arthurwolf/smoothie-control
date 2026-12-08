# Native long-bar entry keyboard

At 172×640 the printer demo Wi-Fi Network name editor allocates one six-key command row although the panel has over 300 px of unused vertical space. Esc, 123, Del and Done break into two lines. The characters in the main grid remain legible. Typed text keeps its trailing caret visible and shows the length count near the SSID limit. At 640×172 the Password editor uses the same actions in a single row with legible labels. The synthetic password paints bullets and a temporary last character. Escape cancels both drafts. Reopening each field restores the exact editor-opening PNG.

Use the native frame-dump executable from qualification receipt `ccb218aaaf574f3fa7e63dab9783417a` with `--run demos/3d-printer wifi.yaml OUT WIDTH HEIGHT --theme themes/material-dark.yaml --tap X,Y --text SAMPLE --key Escape --tap X,Y`. For the portrait SSID replay use “Synthetic long network name 01”. For the landscape password replay use “Synthetic-Panel-Password-42”. No network or machine action was activated.

| Viewport | Editor | Tap | Open PNG SHA-256 | Filled PNG SHA-256 | Reopened PNG SHA-256 |
| --- | --- | --- | --- | --- | --- |
| 640×172 | Password | (430,84) | `b715c680b651abaecb1517ece1712ea2266052b1948d262575536c0d21fe06ea` | `4975341fea0b2f40201897071ddb189e149907197ffba5adeff3042b189f26e0` | `b715c680b651abaecb1517ece1712ea2266052b1948d262575536c0d21fe06ea` |
| 172×640 | Network name | (70,102) | `0ab5bfba33315a96e7405bd81c6a49eee080ce95dd31da8df9da4a0ef3017064` | `f32ccb0e99411eebecd07d90c73c9520e903270190d09756ad5dae1e65d92f02` | `0ab5bfba33315a96e7405bd81c6a49eee080ce95dd31da8df9da4a0ef3017064` |

The weighted command row is shared by the text, SSID and password models. Multiline adds another action to that row. The native renderer and browser use corresponding entry models, so the change must account for both. A taller layout can use two command rows if the same row structure drives direction input, linear focus, rendered hit bounds and selected-key restoration after resize. Confirm on an unrelated field and the alternate symbols and multiline faces. Keep the compact landscape and round behavior usable.

The CNC command field reproduced the same clipped command labels at 172×640 in Blueprint Dark. Tap (80,168), type “synthetic test draft”, cancel with Escape, then reopen at the same point. The reopened image matches the initial editor, and the draft was never committed. Filled PNG SHA-256 `6435336e921dfbca74f828adbb141520e88dbfcf1702fe06198d053bde86bf79`.

The first repair wrapped command rows on rectangular viewports under 216 px wide and at least 240 px tall. Display, picking and direction navigation use the same row structure. The firmware entry suite passed 30 cases and 134,270 checks, including selection across resize, symbol switching and the multiline layout (build receipt `8e922fe1f81645e5989776e571b5e93d`).

At 172×640, the rebuilt native software renderer shows every command label on one line in the Wi-Fi Network name and CNC Controller command editors. Escape restores the original draft in both. The CNC field moved with the separate title layout repair. Use (80,154) to open it in the current layout. At 640×172 the loaded and blank password editor PNGs match the baseline byte for byte. The browser entry-model suite passed all 52 tests, including portrait picking, direction, draft and resize (build receipt `30a14e8d7b1d449789fc7e23e520be69`). Browser and breakpoint-neighbor captures remain open.

| 172×640 editor | After open and reopened PNG SHA-256 | After filled PNG SHA-256 |
| --- | --- | --- |
| Wi-Fi Network name | `b39e35ead4738e9adc10be9507133dabf7e793591335a8d23d469029decba4d4` | `0e027408690b284d798e6e87a3eec92191b25e8450592631eeaa896421b7066a` |
| CNC Controller command | `1bd68e5b64176790fc8072518d999040c72fe55f71fc98d157f6c399b5ff87cb` | `c81495b16ca7ab3b4464d53c5acfec5d83a364505a44fa5a590067a055d2ed54` |

The native Wi-Fi editor at 215×239, 216×240 and 239×240 still broke Esc and Done across lines with the first threshold. At 215×240, the wrapped layout fit. At 256×240 and 272×240, the single row fit in Material Dark. The revised shared boundary is 256 px wide by 208 px tall for the six-command editor. Firmware multiline has its own 360 px width and 240 px height boundary because it has up to nine commands and a taller draft. The updated browser suite passed 52 tests including the 255 and 256 px boundary (build receipt `934d88a266724bae9218ba9939517ee5`). The updated native suite passed 30 cases and 134,272 checks (build receipt `985b54353fa3456ab60ae253c5e21b97`). The rebuilt native Wi-Fi editor fits every command at all three reproduced sizes, plus 255×208 and 256×208 on either side of the new width breakpoint.

The production browser preset list does not expose a 172×640 viewport. An isolated build added temporary preset choices for the exact panel and boundary sizes (build receipt `1593208577f24f3db73e665edb17a9a2`). The normal browser focus and entry controller then opened the disconnected demo Wi-Fi field in grid mode. All six command labels fit at 172×640, 255×208, 256×208 and 640×172. The first two show two rows and the latter two show one. Each replay picked a letter, confirmed the open draft, and clicked Esc without changing the field. The landscape underscore visually sits low in the character row. Check the character line height separately from the command row.

The 172×640 browser draft capture SHA-256 is `aa8966f94acfba26d62dc773bdb0ea01093ab7e6cae7cb040611e4290cf0e587`. This is the exact engine viewport with the host's preview scaling.

| Native boundary capture | After PNG SHA-256 |
| --- | --- |
| 215×239 | `328f11ba18dc49767369bd821645b3fcc305aa54c44e0010b90ec3abfec4caa0` |
| 216×240 | `cb14fc1205864d0276c566c92b295152234e299d1cdbbdedbb9a438159473257` |
| 239×240 | `32d810e89ef01c08c5d946355ce7a46c5037a5ce97a0c73fdf031520973f64f1` |
| 255×208 | `66a07dfcab5da46e595196da14d5b7ce9fa33fd85426747434fe7b5c97b5c64f` |
| 256×208 | `48ab504abf70ce1dd65ecd4bcada67399674691f93e697096a8bffc3ceecb30c` |

At the supported 600×450 rectangular geometry, the native demo Wi-Fi Password editor has readable single-line commands and a fully visible masked draft. Tap (450,100), type the synthetic password used above, press Escape, and tap (450,100) again. The last typed digit is briefly visible. The reopened image is byte-identical to the initially blank editor, confirming cancellation, and the Wi-Fi screen is the only source read. The renderer emits no separate Escape frame in this direct-entry fixture. Open/reopened PNG SHA-256 `b3c1c79a5f429d900590ca2fe8080e3b7de63590dacf8aac5a068801c78e8423`. Filled PNG SHA-256 `b3d822628d086cf5c0932a3db499aecf4fac925f35d3633bdb2a8487c213b73c`.

The same 600×450 native fixture also verifies commit and reopen. Tap Password (450,100), enter the synthetic draft, tap Done (536,285), then reopen Password. The screen shows asterisks after Done. The reopened editor contains only bullets, with the caret at the end and no last-character preview. No Wi-Fi action was selected. Committed screen PNG SHA-256 `8366edfc9971baa71269d3b0a51b2aeb74e24584bf33245be32b912fba755c68`. Reopened editor PNG SHA-256 `0a838ecaa8fc6d6fe59779dfff8af09bccf8f5595ac931e0cbdceb15e4517844`.
