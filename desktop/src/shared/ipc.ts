/** Contract shared by the Electron main process, the preload script and the web renderer. Types and constants only. */
export const APP_ORIGIN = 'app://smoothie';
/** Transparent margin around the panel, in CSS pixels; it holds the drop shadow and the resize grip. */
export const MARGIN = 14;
/** Height of the optional title bar, in CSS pixels. */
export const TITLEBAR = 34;
export const MIN_SCALE = 0.25;
export const MAX_SCALE = 4;

export interface Rect { x: number; y: number; width: number; height: number }

/** Everything the desktop shell remembers between runs; stored as JSON in the user-data folder. */
export interface DesktopSettings {
 version: 1;
 display_id: string;
 round_id: string;
 show_floats: boolean;
 /** Built-in interface family id, `demo`, or `custom` for a folder/SD package that cannot be restored automatically. */
 interface_id: string;
 scale: number;
 titlebar: boolean;
 shadow: boolean;
 always_on_top: boolean;
 opacity: number;
 remember_position: boolean;
 position: { x: number; y: number } | null;
 settings_bounds: Rect | null;
 controls_bounds: Rect | null;
 controls_on_top: boolean;
 settings_section: string;
 /** Serial devices (vendor:product:serial) the user already approved; they are reused without asking again. */
 serial_known: string[];
 auto_select_serial: boolean;
}

export const DEFAULT_SETTINGS: DesktopSettings = {
 version: 1, display_id: 'esp-round', round_id: '', show_floats: false, interface_id: 'universal', scale: 1.4,
 titlebar: true, shadow: true, always_on_top: false, opacity: 1, remember_position: true, position: null,
 settings_bounds: null, controls_bounds: null, controls_on_top: true, settings_section: 'interface', serial_known: [], auto_select_serial: true,
};

export interface CatalogueEntry { id: string; label: string; detail?: string }
export interface NamedEntry { id: string; label: string; group?: string }

/** What the renderer tells the main process so native menus can show current choices. */
export interface UiReport {
 display: { width: number; height: number; round: boolean; label: string };
 theme: string;
 interface_id: string;
 interface_label: string;
 connection: string;
 catalogue: CatalogueEntry[];
 displays: NamedEntry[];
 themes: NamedEntry[];
}

export interface WinState { fullscreen: boolean; focused: boolean }

/** Requests the main process sends to the renderer, because only the renderer can open its own pop-up windows. */
export type DesktopCommand =
 | { type: 'open'; window: 'settings' | 'controls'; section?: string }
 | { type: 'set-theme'; id: string }
 | { type: 'reload-interface' }
 | { type: 'toast'; text: string };

export interface AppInfo { name: string; version: string; electron: string; chrome: string; node: string; platform: string; arch: string; user_data: string; packaged: boolean }

/** API exposed on `window.smoothieDesktop` by the preload script. */
export interface DesktopBridge {
 info(): Promise<AppInfo>;
 settings: { get(): Promise<DesktopSettings>; set(patch: Partial<DesktopSettings>): Promise<DesktopSettings>; reset(): Promise<DesktopSettings>; onChange(callback: (settings: DesktopSettings) => void): () => void };
 report(state: UiReport): void;
 onCommand(callback: (command: DesktopCommand) => void): () => void;
 onWindowState(callback: (state: WinState) => void): () => void;
 requestGesture(id: number): Promise<void>;
 window: { setScale(scale: number): void; scaleBy(factor: number): void; moveStart(): void; moveTo(dx: number, dy: number): void; minimize(): void; close(): void; toggleFullscreen(): void; center(): void; focus(name: 'settings' | 'controls'): void };
 app: { quit(): void; reload(): void; openUserData(): void; openExternal(url: string): void; devtools(): void };
}
