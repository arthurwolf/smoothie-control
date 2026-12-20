import type { CoreEffect } from '@smoothie-control/contracts';

/** Only runtime-owned controls may issue an ownerless machine request. */
export function is_ownerless_system_request(effect: Extract<CoreEffect, {kind:'machine_request'}>, session_id: number): boolean {
 const {origin, key, intent, direct_activation} = effect;
 if (origin.service !== 'core' || origin.session_id !== session_id || key.session_id !== session_id || origin.screen_instance_id !== undefined || origin.plugin_id !== undefined) return false;
 return direct_activation === true && ((intent.kind === 'unlock' && (origin.node_id === '~alarm.unlock' || origin.node_id === '~alarm.home')) || (intent.kind === 'connect' && origin.node_id === '~alarm.reconnect') || (intent.kind === 'home' && origin.node_id === '~home.axis'))
  || direct_activation !== true && intent.kind === 'refresh_status' && origin.node_id === '~alarm.refresh';
}
