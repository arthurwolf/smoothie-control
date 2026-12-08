import { app, BrowserWindow, dialog, ipcMain, Menu, nativeImage, screen, session, shell, type WebContents, type BrowserWindowConstructorOptions } from 'electron';
import { join } from 'node:path';
import { MARGIN, MAX_SCALE, MIN_SCALE, TITLEBAR, type AppInfo, type DesktopCommand, type DesktopSettings, type Rect, type UiReport, type WinState } from '../shared/ipc';
import { build_edit_menu, build_menu } from './menu';
import { configure_session, register_scheme, serve_renderer } from './session';
import { SettingsStore } from './settings';

declare const __dirname: string;
type ChildKind = 'settings' | 'controls';

register_scheme();
if (!app.requestSingleInstanceLock()) app.quit();

let settings: SettingsStore;
let main: BrowserWindow | undefined;
let ui: UiReport | undefined;
let shown = false;
let drag_origin: [number, number] = [0, 0];
const children = new Map<ChildKind, BrowserWindow>();
const preload = join(app.getAppPath(), 'dist/preload.cjs');
const icon = (): Electron.NativeImage | undefined => { const image = nativeImage.createFromPath(join(app.getAppPath(), 'build/icon.png')); return image.isEmpty() ? undefined : image; };
const web_preferences = { preload, sandbox: true, contextIsolation: true, nodeIntegration: false, spellcheck: false, autoplayPolicy: 'no-user-gesture-required' as const };

const command = (value: DesktopCommand): void => { if (main && !main.isDestroyed()) main.webContents.send('command', value); };
const win_state = (): WinState => ({ fullscreen: main?.isFullScreen() ?? false, focused: main?.isFocused() ?? false });
const send_win_state = (): void => { if (main && !main.isDestroyed()) main.webContents.send('win:state', win_state()); };

function work_area(): Rect { return screen.getDisplayMatching(main?.getBounds() ?? screen.getPrimaryDisplay().bounds).workArea; }
const extra = (): { w: number; h: number } => ({ w: 2 * MARGIN, h: 2 * MARGIN + (settings.get().titlebar ? TITLEBAR : 0) });

/** Largest and smallest scale at which the whole panel fits the screen / keeps the title bar usable. */
function scale_limits(): { min: number; max: number } {
 const d = ui?.display ?? { width: 360, height: 360 };
 const wa = work_area(); const e = extra();
 const max = Math.max(MIN_SCALE, Math.min(MAX_SCALE, (wa.width - e.w) / d.width, (wa.height - e.h) / d.height));
 return { min: Math.min(max, Math.max(MIN_SCALE, (260 - e.w) / d.width)), max };
}

/** Resize the window to the panel size at the saved scale, around its current center. */
function apply_size(recenter = false): void {
 if (!main || main.isDestroyed() || !ui || main.isFullScreen()) return;
 const { min, max } = scale_limits();
 const scale = Math.min(max, Math.max(min, settings.get().scale));
 if (Math.abs(scale - settings.get().scale) > 1e-6) { settings.set({ scale }); return; }
 const e = extra();
 const width = Math.round(ui.display.width * scale + e.w);
 const height = Math.round(ui.display.height * scale + e.h);
 const b = main.getBounds();
 if (b.width === width && b.height === height && !recenter) return;
 const wa = work_area();
 let x = Math.round(b.x + (b.width - width) / 2);
 let y = Math.round(b.y + (b.height - height) / 2);
 if (recenter) { x = Math.round(wa.x + (wa.width - width) / 2); y = Math.round(wa.y + (wa.height - height) / 2); }
 x = Math.min(Math.max(x, wa.x), Math.max(wa.x, wa.x + wa.width - width));
 y = Math.min(Math.max(y, wa.y), Math.max(wa.y, wa.y + wa.height - height));
 main.setMinimumSize(Math.min(width, 200), Math.min(height, 200));
 main.setBounds({ x, y, width, height });
}

const on_screen = (rect: Rect): boolean => screen.getAllDisplays().some(d => rect.x + 40 < d.workArea.x + d.workArea.width && rect.x + rect.width - 40 > d.workArea.x && rect.y + 20 < d.workArea.y + d.workArea.height && rect.y + 40 > d.workArea.y);

function create_main(): void {
 const s = settings.get();
 main = new BrowserWindow({ width: 420, height: 460, show: false, frame: false, transparent: true, hasShadow: false, backgroundColor: '#00000000', resizable: true, maximizable: false, fullscreenable: true, alwaysOnTop: s.always_on_top, title: 'Smoothie Control', ...(icon() ? { icon: icon()! } : {}), webPreferences: web_preferences });
 const window = main;
 window.setMenuBarVisibility(false);
 window.setOpacity(s.opacity);
 void window.loadURL('app://smoothie/');
 setTimeout(reveal_main, 5000);
 window.webContents.on('did-finish-load', () => { window.webContents.setZoomFactor(1); void window.webContents.setVisualZoomLevelLimits(1, 1); });
 let move_timer: ReturnType<typeof setTimeout> | undefined;
 window.on('move', () => { if (!shown || window.isFullScreen()) return; if (move_timer) clearTimeout(move_timer); move_timer = setTimeout(() => { const [x, y] = window.getPosition(); if (settings.get().remember_position && x !== undefined && y !== undefined) settings.set({ position: { x, y } }); }, 400); });
 window.on('enter-full-screen', send_win_state);
 window.on('leave-full-screen', () => { send_win_state(); apply_size(); });
 window.on('focus', send_win_state);
 window.on('blur', send_win_state);
 window.on('closed', () => { main = undefined; for (const child of children.values()) if (!child.isDestroyed()) child.destroy(); app.quit(); });
 window.webContents.on('context-menu', () => { build_menu(menu_context).popup({ window }); });
 window.webContents.on('will-navigate', (event, url) => { if (!url.startsWith('app://')) { event.preventDefault(); open_external(url); } });
 window.webContents.setWindowOpenHandler(({ url, frameName }) => {
  const kind: ChildKind | undefined = frameName === 'smoothie-settings' ? 'settings' : frameName === 'smoothie-controls' ? 'controls' : undefined;
  if (url === 'about:blank' && kind) return { action: 'allow', overrideBrowserWindowOptions: child_options(kind, window) };
  open_external(url);
  return { action: 'deny' };
 });
 window.webContents.on('did-create-window', (child, details) => {
  const kind: ChildKind = details.frameName === 'smoothie-settings' ? 'settings' : 'controls';
  children.set(kind, child);
  child.setMenu(null);
  child.webContents.on('context-menu', (_event, params) => {
   if (params.isEditable || params.selectionText) build_edit_menu(params.editFlags).popup({ window: child });
  });
  child.webContents.on('did-finish-load', () => { child.webContents.setZoomFactor(1); });
  install_shortcuts(child.webContents, false);
  const save = (): void => { if (child.isDestroyed() || child.isMinimized() || child.isMaximized()) return; settings.set(kind === 'settings' ? { settings_bounds: child.getBounds() } : { controls_bounds: child.getBounds() }); };
  child.on('resized', save); child.on('moved', save); child.on('close', save);
  child.on('closed', () => { if (children.get(kind) === child) children.delete(kind); });
 });
 install_shortcuts(window.webContents, true);
}

/** Show the window once the renderer has reported its panel size, so it never flashes at the wrong size. */
function reveal_main(): void {
 const window = main;
 if (shown || !window || window.isDestroyed()) return;
 shown = true;
 apply_size(true);
 const p = settings.get().position; const b = window.getBounds();
 if (settings.get().remember_position && p && on_screen({ x: p.x, y: p.y, width: b.width, height: b.height })) window.setPosition(p.x, p.y);
 window.show();
 if (settings.get().always_on_top) window.setAlwaysOnTop(true, 'floating');
}

function child_options(kind: ChildKind, panel: BrowserWindow): BrowserWindowConstructorOptions {
 const s = settings.get();
 const saved = kind === 'settings' ? s.settings_bounds : s.controls_bounds;
 const defaults = kind === 'settings' ? { width: 940, height: 700 } : { width: 340, height: 480 };
 const bounds = saved && on_screen(saved) ? saved : defaults;
 return {
  ...bounds, minWidth: kind === 'settings' ? 700 : 300, minHeight: kind === 'settings' ? 480 : 360, show: true, frame: true, transparent: false, backgroundColor: '#111317', autoHideMenuBar: true, fullscreenable: false, maximizable: kind === 'settings', alwaysOnTop: kind === 'controls' && s.controls_on_top,
  ...(kind === 'settings' ? { parent: panel } : {}),
  title: kind === 'settings' ? 'Smoothie Control Settings' : 'Smoothie Control Controls', ...(icon() ? { icon: icon()! } : {}), webPreferences: web_preferences,
 };
}

function open_external(url: string): void { if (/^https?:\/\//i.test(url)) void shell.openExternal(url); }

/** Keyboard shortcuts work in every window; menu accelerators do not exist in a frameless window. */
function install_shortcuts(wc: WebContents, is_main: boolean): void {
 wc.on('before-input-event', (event, input) => {
  if (input.type !== 'keyDown') return;
  const mod = input.control || input.meta; const key = input.key; const lower = key.toLowerCase();
  if (mod && key === ',') command({ type: 'open', window: 'settings' });
  else if (mod && lower === 'k') command({ type: 'open', window: 'controls' });
  else if (is_main && (key === 'F11')) toggle_fullscreen();
  else if (is_main && mod && (key === '=' || key === '+')) scale_by(1.1);
  else if (is_main && mod && key === '-') scale_by(1 / 1.1);
  else if (is_main && mod && key === '0') settings.set({ scale: 1 });
  else if (key === 'F12' || (mod && input.shift && lower === 'i')) wc.toggleDevTools();
  else if (mod && lower === 'q') app.quit();
  else return;
  event.preventDefault();
 });
}

function toggle_fullscreen(): void { if (main && !main.isDestroyed()) main.setFullScreen(!main.isFullScreen()); }
function scale_by(factor: number): void { const { min, max } = scale_limits(); settings.set({ scale: Math.min(max, Math.max(min, settings.get().scale * factor)) }); }

const menu_context = {
 get settings(): SettingsStore { return settings; },
 ui: (): UiReport | undefined => ui,
 command,
 fullscreen: (): boolean => main?.isFullScreen() ?? false,
 toggle_fullscreen,
 fit_scale: (): void => { settings.set({ scale: scale_limits().max }); },
 center: (): void => { apply_size(true); },
 minimize: (): void => { main?.minimize(); },
 devtools: (): void => { main?.webContents.toggleDevTools(); },
 about: (): void => { void dialog.showMessageBox({ type: 'info', title: 'About Smoothie Control', message: `Smoothie Control ${app.getVersion()}`, detail: `Desktop shell for the adaptive Smoothie Control panel.\nElectron ${process.versions.electron} · Chromium ${process.versions.chrome}\nSettings: ${app.getPath('userData')}`, buttons: ['OK'], ...(icon() ? { icon: icon()! } : {}) }); },
 quit: (): void => { app.quit(); },
 open_user_data: (): void => { void shell.openPath(app.getPath('userData')); },
};

function wire_ipc(): void {
 const info = (): AppInfo => ({ name: app.getName(), version: app.getVersion(), electron: process.versions.electron, chrome: process.versions.chrome, node: process.versions.node, platform: process.platform, arch: process.arch, user_data: app.getPath('userData'), packaged: app.isPackaged });
 ipcMain.handle('app:info', info);
 ipcMain.handle('settings:get', () => settings.get());
 ipcMain.handle('settings:set', (_e, patch: Partial<DesktopSettings>) => settings.set(patch ?? {}));
 ipcMain.handle('settings:reset', () => settings.reset());
 ipcMain.on('ui:report', (_e, report: UiReport) => {
  const first = ui === undefined; const display_changed = !ui || ui.display.width !== report.display.width || ui.display.height !== report.display.height;
  ui = report;
  if (display_changed && !first) apply_size();
  if (first) reveal_main();
 });
 ipcMain.handle('gesture:run', async (event, id: number) => { if (Number.isInteger(id)) await event.sender.executeJavaScript(`window.__smoothieGesture&&window.__smoothieGesture(${id})`, true); });
 ipcMain.on('win:set-scale', (_e, scale: number) => { if (typeof scale === 'number') { const { min, max } = scale_limits(); settings.set({ scale: Math.min(max, Math.max(min, scale)) }); } });
 ipcMain.on('win:scale-by', (_e, factor: number) => { if (typeof factor === 'number' && factor > 0.2 && factor < 5) scale_by(factor); });
 ipcMain.on('win:move-start', () => { const p = main?.getPosition(); if (p) drag_origin = [p[0] ?? 0, p[1] ?? 0]; });
 ipcMain.on('win:move-to', (_e, dx: number, dy: number) => { if (main && !main.isFullScreen() && Number.isFinite(dx) && Number.isFinite(dy)) main.setPosition(Math.round(drag_origin[0] + dx), Math.round(drag_origin[1] + dy)); });
 ipcMain.on('win:minimize', () => main?.minimize());
 ipcMain.on('win:close', () => main?.close());
 ipcMain.on('win:fullscreen', toggle_fullscreen);
 ipcMain.on('win:center', () => apply_size(true));
 ipcMain.on('win:focus', (_e, name: ChildKind) => { const child = children.get(name); if (child && !child.isDestroyed()) { if (child.isMinimized()) child.restore(); child.show(); child.focus(); } });
 ipcMain.on('app:quit', () => app.quit());
 ipcMain.on('app:reload', () => main?.webContents.reloadIgnoringCache());
 ipcMain.on('app:open-user-data', () => menu_context.open_user_data());
 ipcMain.on('app:open-external', (_e, url: string) => { if (typeof url === 'string') open_external(url); });
 ipcMain.on('app:devtools', () => main?.webContents.toggleDevTools());
}

app.on('second-instance', () => { if (main) { if (main.isMinimized()) main.restore(); main.show(); main.focus(); } });
app.on('window-all-closed', () => app.quit());
app.on('before-quit', () => settings?.flush());

void app.whenReady().then(() => {
 app.setName('Smoothie Control');
 if (process.platform !== 'darwin') Menu.setApplicationMenu(null);
 settings = new SettingsStore();
 const ses = session.defaultSession;
 serve_renderer(ses);
 configure_session(ses, settings, () => main);
 wire_ipc();
 settings.onChange((next, previous) => {
  if (main && !main.isDestroyed()) {
   main.webContents.send('settings:changed', next);
   if (next.always_on_top !== previous.always_on_top) main.setAlwaysOnTop(next.always_on_top, 'floating');
   if (next.opacity !== previous.opacity) main.setOpacity(next.opacity);
   if (next.scale !== previous.scale || next.titlebar !== previous.titlebar) apply_size();
  }
  const controls = children.get('controls');
  if (controls && !controls.isDestroyed() && next.controls_on_top !== previous.controls_on_top) controls.setAlwaysOnTop(next.controls_on_top);
 });
 create_main();
});
