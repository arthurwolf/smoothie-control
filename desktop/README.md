# Smoothie Control desktop

An Electron app that wraps the web app. It shows only the control UI (the round or rectangular panel) in one window. Right click it for the menu.

## Run

```sh
bun run web:build        # compiles web/dist (use the remote build route)
bun run desktop:install  # once: installs Electron
bun run desktop:start    # bundles the main process and launches
bun run desktop:dist     # AppImage/deb, NSIS/portable, dmg into desktop/release
```

On Linux, `start` passes `--no-sandbox` because the downloaded Electron's `chrome-sandbox` helper is not root-owned. To keep the sandbox instead, run `sudo chown root desktop/node_modules/electron/dist/chrome-sandbox && sudo chmod 4755 desktop/node_modules/electron/dist/chrome-sandbox` and remove the flag.

`SMOOTHIE_RENDERER_DIR=/path/to/dist` overrides the folder the app serves.

## Windows

| Window | Opens with | Contains |
|---|---|---|
| Display | starts here | The panel only, on a transparent frameless window. |
| Settings | right click → Settings, `Ctrl+,`, title-bar gear | Interface gallery, SD/folder import, display and layout, connection, theme, input, simulation, window, about. |
| Controls | right click → Controls, `Ctrl+K`, title-bar pad | The simulated encoder, cross and two-button pads. Keys pressed in this window reach the panel. |

Display window: `Alt+drag` moves it, `Ctrl+wheel` or the corner grip resizes it, `Ctrl+=`/`Ctrl+-`/`Ctrl+0` zoom, `F11` full screen, `F12` developer tools.

## Design

- One renderer owns the application, its storage and the machine connection. Settings and Controls are native pop-up windows whose content is rendered by that same Vue app (Teleport), so all three windows always share state.
- The page is served from `app://smoothie/` (secure context, so Web Serial and the folder picker work; no mixed-content block for plain-HTTP controllers). Responses from controllers get permissive CORS headers.
- Serial: the main process answers Chromium's port chooser with a native menu and remembers approved devices. Browser APIs that need a user gesture are re-entered with a real activation (`web/src/gesture.ts`), so a click in Settings can open the port chooser owned by the display window.
- Desktop preferences (display, interface, scale, window options) live in `desktop-settings.json` in the Electron user-data folder. Theme, density, sound, gestures and favorites stay in the app's own storage.
