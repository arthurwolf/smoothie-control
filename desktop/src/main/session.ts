import { app, BrowserWindow, dialog, Menu, net, protocol, type Session } from 'electron';
import { existsSync } from 'node:fs';
import { extname, join, normalize, resolve, sep } from 'node:path';
import { pathToFileURL } from 'node:url';
import { APP_ORIGIN } from '../shared/ipc';
import type { SettingsStore } from './settings';

declare const __dirname: string;

/** Folder holding the compiled web app: bundled resources when packaged, `web/dist` in the repository otherwise. */
export function renderer_root(): string {
 if (process.env.SMOOTHIE_RENDERER_DIR) return resolve(process.env.SMOOTHIE_RENDERER_DIR);
 return app.isPackaged ? join(process.resourcesPath, 'renderer') : resolve(app.getAppPath(), '../web/dist');
}

/** Must run before `app.whenReady()`. */
export function register_scheme(): void {
 protocol.registerSchemesAsPrivileged([{ scheme: 'app', privileges: { standard: true, secure: true, supportFetchAPI: true, corsEnabled: true, stream: true } }]);
}

const MIME: Record<string, string> = { '.html': 'text/html; charset=utf-8', '.js': 'text/javascript; charset=utf-8', '.mjs': 'text/javascript; charset=utf-8', '.css': 'text/css; charset=utf-8', '.json': 'application/json', '.wasm': 'application/wasm', '.svg': 'image/svg+xml', '.png': 'image/png', '.jpg': 'image/jpeg', '.jpeg': 'image/jpeg', '.webp': 'image/webp', '.yaml': 'text/yaml; charset=utf-8', '.txt': 'text/plain; charset=utf-8', '.woff2': 'font/woff2', '.woff': 'font/woff', '.ttf': 'font/ttf' };

const CSP = ["default-src 'self'", "script-src 'self' 'wasm-unsafe-eval'", "style-src 'self' 'unsafe-inline'", "img-src 'self' data: blob:", "media-src 'self' data: blob:", "font-src 'self' data:", "connect-src 'self' http: https: ws: wss: blob: data:", "worker-src 'self' blob:", "object-src 'none'", "base-uri 'none'", "form-action 'none'"].join('; ');

/** Serve the compiled web app from app://smoothie/ so the page is a secure context with working relative fetches. */
export function serve_renderer(ses: Session): void {
 const root = renderer_root();
 ses.protocol.handle('app', async request => {
  const url = new URL(request.url);
  let relative = decodeURIComponent(url.pathname);
  if (relative === '/' || relative === '') relative = '/index.html';
  const target = normalize(join(root, relative));
  if (target !== root && !target.startsWith(root + sep)) return new Response('Forbidden', { status: 403 });
  const file = existsSync(target) ? target : join(root, 'index.html');
  const response = await net.fetch(pathToFileURL(file).href);
  const headers = new Headers(response.headers);
  const type = MIME[extname(file).toLowerCase()];
  if (type) headers.set('content-type', type);
  headers.set('Content-Security-Policy', CSP);
  return new Response(response.body, { status: response.status, headers });
 });
}

const ALLOWED_PERMISSIONS = new Set(['serial', 'fileSystem', 'clipboard-sanitized-write', 'fullscreen', 'window-management']);
const from_app = (origin: string | undefined): boolean => typeof origin === 'string' && origin.startsWith(APP_ORIGIN);
export const serial_key = (port: { vendorId?: string; productId?: string; serialNumber?: string }): string => `${port.vendorId ?? '?'}:${port.productId ?? '?'}:${port.serialNumber ?? ''}`;

/** Permissions, serial chooser, CORS relaxation for controllers and a strict content security policy. */
export function configure_session(ses: Session, settings: SettingsStore, parent: () => BrowserWindow | undefined): void {
 ses.setPermissionCheckHandler((_wc, permission, origin) => ALLOWED_PERMISSIONS.has(permission) && from_app(origin));
 ses.setPermissionRequestHandler((_wc, permission, callback, details) => callback(ALLOWED_PERMISSIONS.has(permission) && from_app(details.requestingUrl)));
 // getPorts() only lists devices the user approved before.
 ses.setDevicePermissionHandler(details => details.deviceType === 'serial' && from_app(details.origin) && settings.get().serial_known.includes(serial_key(details.device as Electron.SerialPort)));
 ses.on('select-serial-port', (event, ports, wc, callback) => {
  event.preventDefault();
  const owner = BrowserWindow.fromWebContents(wc) ?? parent();
  if (ports.length === 0) {
   const options = { type: 'info' as const, title: 'No serial device', message: 'No serial device found.', detail: 'Plug in the Smoothieboard USB cable, then press Connect again. On Linux, your user must be in the dialout (or uucp) group.', buttons: ['OK'] };
   void (owner ? dialog.showMessageBox(owner, options) : dialog.showMessageBox(options)).then(() => callback(''));
   return;
  }
  const known = settings.get().serial_known;
  const remembered = ports.filter(port => known.includes(serial_key(port)));
  const pick = (port: Electron.SerialPort | undefined): void => {
   if (port) { const key = serial_key(port); if (!known.includes(key)) settings.set({ serial_known: [...known, key].slice(-32) }); }
   callback(port?.portId ?? '');
  };
  if (settings.get().auto_select_serial && remembered.length === 1) { pick(remembered[0]); return; }
  let chosen: Electron.SerialPort | undefined;
  const menu = Menu.buildFromTemplate([
   { label: 'Choose a serial device', enabled: false }, { type: 'separator' },
   ...ports.map(port => ({ label: `${port.displayName || port.portName}  (${port.portName}${port.vendorId ? `, ${port.vendorId}:${port.productId}` : ''})`, click: () => { chosen = port; } })),
   { type: 'separator' }, { label: 'Cancel' },
  ]);
  menu.popup({ ...(owner ? { window: owner } : {}), callback: () => { setTimeout(() => pick(chosen), 60); } });
 });
 ses.webRequest.onHeadersReceived((details, callback) => {
  const headers = { ...(details.responseHeaders ?? {}) };
  if (details.url.startsWith(APP_ORIGIN)) headers['Content-Security-Policy'] = [CSP];
  else if (from_app(details.referrer) || from_app((details as unknown as { origin?: string }).origin)) {
   for (const key of Object.keys(headers)) if (key.toLowerCase().startsWith('access-control-allow-')) delete headers[key];
   headers['Access-Control-Allow-Origin'] = ['*']; headers['Access-Control-Allow-Methods'] = ['GET, POST, PUT, DELETE, OPTIONS']; headers['Access-Control-Allow-Headers'] = ['*'];
  }
  callback({ responseHeaders: headers });
 });
}
