import { contextBridge, ipcRenderer } from 'electron';
import type { DesktopBridge } from '../shared/ipc';

const subscribe = <T>(channel: string, callback: (value: T) => void): (() => void) => {
 const listener = (_event: unknown, value: T): void => callback(value);
 ipcRenderer.on(channel, listener);
 return () => { ipcRenderer.removeListener(channel, listener); };
};

const bridge: DesktopBridge = {
 info: () => ipcRenderer.invoke('app:info'),
 settings: { get: () => ipcRenderer.invoke('settings:get'), set: patch => ipcRenderer.invoke('settings:set', patch), reset: () => ipcRenderer.invoke('settings:reset'), onChange: callback => subscribe('settings:changed', callback) },
 report: state => ipcRenderer.send('ui:report', state),
 onCommand: callback => subscribe('command', callback),
 onWindowState: callback => subscribe('win:state', callback),
 requestGesture: id => ipcRenderer.invoke('gesture:run', id),
 window: {
  setScale: scale => ipcRenderer.send('win:set-scale', scale), scaleBy: factor => ipcRenderer.send('win:scale-by', factor),
  moveStart: () => ipcRenderer.send('win:move-start'), moveTo: (dx, dy) => ipcRenderer.send('win:move-to', dx, dy),
  minimize: () => ipcRenderer.send('win:minimize'), close: () => ipcRenderer.send('win:close'), toggleFullscreen: () => ipcRenderer.send('win:fullscreen'),
  center: () => ipcRenderer.send('win:center'), focus: name => ipcRenderer.send('win:focus', name),
 },
 app: { quit: () => ipcRenderer.send('app:quit'), reload: () => ipcRenderer.send('app:reload'), openUserData: () => ipcRenderer.send('app:open-user-data'), openExternal: url => ipcRenderer.send('app:open-external', url), devtools: () => ipcRenderer.send('app:devtools') },
};
contextBridge.exposeInMainWorld('smoothieDesktop', bridge);
