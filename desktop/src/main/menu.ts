import { Menu, type MenuItemConstructorOptions } from 'electron';
import type { DesktopCommand, UiReport } from '../shared/ipc';
import type { SettingsStore } from './settings';

/** Everything the right-click menu needs from the main process. */
export interface MenuContext {
 readonly settings: SettingsStore;
 ui(): UiReport | undefined;
 command(command: DesktopCommand): void;
 fullscreen(): boolean;
 toggle_fullscreen(): void;
 fit_scale(): void;
 center(): void;
 minimize(): void;
 devtools(): void;
 about(): void;
 quit(): void;
 open_user_data(): void;
}

const SCALES = [0.5, 0.75, 1, 1.25, 1.5, 2, 3];
const OPACITIES = [1, 0.9, 0.75, 0.5];

/** The one right-click menu of the display window; every entry is also reachable from the Settings window. */
export function build_menu(ctx: MenuContext): Menu {
 const s = ctx.settings.get();
 const ui = ctx.ui();
 const set = ctx.settings.set.bind(ctx.settings);
 const open = (window: 'settings' | 'controls', section?: string): (() => void) => () => ctx.command({ type: 'open', window, ...(section ? { section } : {}) });
 const displays: MenuItemConstructorOptions[] = [];
 let group: string | undefined;
 for (const entry of ui?.displays ?? []) {
  if (group !== undefined && entry.group !== group) displays.push({ type: 'separator' });
  group = entry.group;
  displays.push({ label: entry.label, type: 'radio', checked: entry.id === s.display_id, click: () => { set({ display_id: entry.id }); } });
 }
 const template: MenuItemConstructorOptions[] = [
  { label: ui ? `${ui.interface_label || 'No interface loaded'}` : 'Smoothie Control', enabled: false },
  { label: ui ? `Machine: ${ui.connection}` : 'Starting…', enabled: false },
  { type: 'separator' },
  { label: 'Settings…', accelerator: 'CommandOrControl+,', registerAccelerator: false, click: open('settings') },
  { label: 'Controls…', accelerator: 'CommandOrControl+K', registerAccelerator: false, click: open('controls') },
  { label: 'Connect to machine…', click: open('settings', 'connection') },
  { type: 'separator' },
  { label: 'Interface', submenu: [
   ...(ui?.catalogue ?? []).map<MenuItemConstructorOptions>(entry => ({ label: entry.label, type: 'radio', checked: entry.id === ui?.interface_id, click: () => { set({ interface_id: entry.id }); } })),
   { type: 'separator' }, { label: 'Browse and import…', click: open('settings', 'interface') }, { label: 'Reload interface', click: () => ctx.command({ type: 'reload-interface' }) },
  ] },
  { label: 'Display', submenu: [...displays, { type: 'separator' }, { label: 'More display options…', click: open('settings', 'display') }] },
  { label: 'Theme', submenu: (ui?.themes ?? []).map<MenuItemConstructorOptions>(theme => ({ label: theme.label, type: 'radio', checked: theme.id === ui?.theme, click: () => ctx.command({ type: 'set-theme', id: theme.id }) })) },
  { label: 'Size', submenu: [
   ...SCALES.map<MenuItemConstructorOptions>(scale => ({ label: `${Math.round(scale * 100)}%`, type: 'radio', checked: Math.abs(s.scale - scale) < 0.01, click: () => { set({ scale }); } })),
   { type: 'separator' }, { label: 'Fit to screen', click: () => ctx.fit_scale() },
   { label: 'Zoom with Ctrl + mouse wheel', enabled: false },
  ] },
  { label: 'Window', submenu: [
   { label: 'Always on top', type: 'checkbox', checked: s.always_on_top, click: () => { set({ always_on_top: !s.always_on_top }); } },
   { label: 'Title bar', type: 'checkbox', checked: s.titlebar, click: () => { set({ titlebar: !s.titlebar }); } },
   { label: 'Shadow', type: 'checkbox', checked: s.shadow, click: () => { set({ shadow: !s.shadow }); } },
   { label: 'Opacity', submenu: OPACITIES.map<MenuItemConstructorOptions>(value => ({ label: `${Math.round(value * 100)}%`, type: 'radio', checked: Math.abs(s.opacity - value) < 0.01, click: () => { set({ opacity: value }); } })) },
   { label: 'Full screen', type: 'checkbox', accelerator: 'F11', registerAccelerator: false, checked: ctx.fullscreen(), click: () => ctx.toggle_fullscreen() },
   { type: 'separator' },
   { label: 'Remember position', type: 'checkbox', checked: s.remember_position, click: () => { set({ remember_position: !s.remember_position }); } },
   { label: 'Center on screen', click: () => ctx.center() },
   { label: 'Minimize', click: () => ctx.minimize() },
   { label: 'Alt + drag moves the window', enabled: false },
  ] },
  { type: 'separator' },
  { label: 'Open settings folder', click: () => ctx.open_user_data() },
  { label: 'Developer tools', accelerator: 'F12', registerAccelerator: false, click: () => ctx.devtools() },
  { label: 'About Smoothie Control', click: () => ctx.about() },
  { label: 'Quit', accelerator: 'CommandOrControl+Q', registerAccelerator: false, click: () => ctx.quit() },
 ];
 return Menu.buildFromTemplate(template);
}

/** Cut/copy/paste menu for text fields in the Settings window. */
export function build_edit_menu(): Menu {
 return Menu.buildFromTemplate([{ role: 'cut' }, { role: 'copy' }, { role: 'paste' }, { type: 'separator' }, { role: 'selectAll' }]);
}
