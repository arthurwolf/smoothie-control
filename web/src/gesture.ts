import type { DesktopBridge } from '../../desktop/src/shared/ipc';

type GestureWindow = Window & { smoothieDesktop?: DesktopBridge; __smoothieGesture?: (id: number) => void };
const pending = new Map<number, () => void>();
let counter = 0;

/**
 * Run an action that browsers only allow during a user gesture (serial port chooser, folder picker).
 * In the browser this just runs the action. In the desktop shell the settings and controls windows
 * are separate documents, so the main process re-enters this window with a real user activation.
 */
export function with_gesture<T>(action: () => Promise<T>): Promise<T> {
 const host = window as GestureWindow;
 const bridge = host.smoothieDesktop;
 if (!bridge || navigator.userActivation?.isActive) return action();
 host.__smoothieGesture ??= (id: number): void => { const run = pending.get(id); pending.delete(id); run?.(); };
 return new Promise<T>((resolve, reject) => {
  const id = ++counter;
  pending.set(id, () => { action().then(resolve, reject); });
  bridge.requestGesture(id).catch(error => { pending.delete(id); reject(error); });
 });
}
