import type { Action, AssetReference, ComponentRegistry, DialogDefinition, JsonValue, MachineIntent, PluginEffect, RequestKey, Result, Tone } from '@smoothie-control/contracts';
import { fields, is_record, type GuestRequest, type Json } from './abi/codec';
import { failure } from './abi/errors';
import { scene_preflight, valid_asset_path } from './scene_bridge';
import type { Budgets } from './limits';
export interface OperationScope { session_id: number; plugin_id: string; package_revision: string; package_id: string; dialogs: Set<string>; used_dialogs?:Set<string>; scene_revision: number; }
export interface RoutedOperation { effects: PluginEffect[]; finish?: JsonValue; scene_revision?: number; opened_dialog?: string; closed_dialog?: string; }
const text_bytes=(value:string):number=>new TextEncoder().encode(value).length;
/** Validate machine payload as a closed canonical intent, including rejection of claimed authority. */
export function machine_intent(value: Json | undefined): Result<MachineIntent> {
  if (!is_record(value) || typeof value.kind !== 'string') return failure('invalid_payload', 'MachineIntent required');
  const keys: Record<string, readonly string[]> = { connect: [], disconnect: [], refresh_status: [], query: ['query_kind'], home: ['axes'], jog: ['axis','delta','feed_rate'], set_output: ['output_id','value','unit'], job_list: [], job_select: ['path'], job_start: [], job_pause: [], job_resume: [], job_cancel: [], stop: [], console_command: ['text'], set_override: ['target','percent'], set_babystep: ['axis','delta'], set_z_offset: ['value'], set_tool: ['tool'], set_work_offset: ['index'] };
  const required = Object.hasOwn(keys,value.kind)?keys[value.kind]:undefined; if (!required || !fields(value, ['kind',...required,...(value.kind === 'set_work_offset' ? ['zero_axes'] : [])], ['kind',...required])) return failure('invalid_payload', 'Unknown machine intent or authority field');
  for (const name of ['axis','query_kind','output_id','unit','text','target']) if (required.includes(name) && (typeof value[name] !== 'string' || !(value[name] as string).length || text_bytes(value[name] as string) > 4096)) return failure('invalid_payload', `Invalid ${name}`);
  if (value.kind === 'home' && (!Array.isArray(value.axes) || value.axes.length > 16 || value.axes.some(axis => typeof axis !== 'string' || axis.length===0 || text_bytes(axis) > 32))) return failure('invalid_payload', 'Invalid axes');
  for (const name of ['delta','feed_rate','value','percent','tool','index']) if (required.includes(name) && (typeof value[name] !== 'number' || !Number.isFinite(value[name]))) return failure('invalid_payload', `Invalid ${name}`);
  if (value.kind === 'jog' && (value.feed_rate as number) <= 0) return failure('invalid_payload', 'Feed rate must be positive');
  if (value.kind === 'set_work_offset' && value.zero_axes !== undefined && (!Array.isArray(value.zero_axes) || value.zero_axes.length > 3 || value.zero_axes.some(axis => typeof axis !== 'string' || axis.length===0 || text_bytes(axis) > 32))) return failure('invalid_payload', 'Invalid zero_axes');
  if (value.kind === 'job_select' && !valid_asset_path(value.path)) return failure('invalid_path', 'Invalid machine file path');
  return { ok: true, value: value as unknown as MachineIntent };
}
/** Route one already accepted request; this does no I/O and creates no host authority. */
export function route_operation(request: GuestRequest, key: RequestKey, scope: OperationScope, limits: Budgets, registry?: ComponentRegistry): Result<RoutedOperation> {
  const payload = request.payload, effects: PluginEffect[] = [];
  const allowed = (keys: string[], required = keys): boolean => fields(payload, keys, required);
  const action = (value: Action): void => { effects.push({ kind: 'core_action', key, session_id: scope.session_id, action: value }); };
  switch (request.operation) {
    case 'scene.present': {
      if (!allowed(['screen']) || payload.screen===undefined) return failure('invalid_payload', 'scene.present fields');
      const screen = scene_preflight(payload.screen, limits, registry); if (!screen.ok) return screen;
      effects.push({ kind: 'scene_changed', session_id: scope.session_id, screen: screen.value, key, scene_revision:scope.scene_revision+1 });
      return { ok: true, value: { effects, scene_revision: scope.scene_revision + 1 } };
    }
    case 'navigation.request': {
      if (!allowed(['action']) || !is_record(payload.action)) return failure('invalid_payload', 'Navigation action required');
      const value = payload.action;
      if (value.kind === 'back' && fields(value, ['kind'], ['kind'])) action({ kind: 'back' });
      else if (value.kind === 'navigate' && fields(value, ['kind','target','mode'], ['kind','target','mode']) && valid_asset_path(value.target) && (value.mode === 'push' || value.mode === 'replace')) action(value as unknown as Action);
      else return failure('invalid_payload', 'Canonical navigate/back required');
      break;
    }
    case 'dialog.open': {
      if (!allowed(['dialog']) || !is_record(payload.dialog)) return failure('invalid_payload', 'Dialog required');
      const dialog = payload.dialog;
      if (!fields(dialog, ['id','text','choices','cancelable','input'], ['id','text','choices','cancelable']) || typeof dialog.id !== 'string' || !/^[a-zA-Z0-9_-]{1,64}$/.test(dialog.id) || typeof dialog.text !== 'string' || text_bytes(dialog.text) > 16384 || typeof dialog.cancelable !== 'boolean' || !Array.isArray(dialog.choices) || !dialog.choices.length || dialog.choices.length > 16) return failure('invalid_payload', 'Invalid dialog');
      if ((scope.used_dialogs??scope.dialogs).size >= limits.handles || (scope.used_dialogs??scope.dialogs).has(dialog.id)) return failure('resource_exhausted', 'Dialog handle collision/limit');
      const choices = new Set<string>();
      for (const choice of dialog.choices) { if (!is_record(choice) || !fields(choice,['id','label'],['id','label']) || typeof choice.id !== 'string' || !choice.id.length || text_bytes(choice.id)>64 || typeof choice.label !== 'string' || !choice.label.length || text_bytes(choice.label)>1024 || choices.has(choice.id)) return failure('invalid_payload', 'Invalid dialog choice'); choices.add(choice.id); }
      if (dialog.input !== undefined && (!is_record(dialog.input) || !fields(dialog.input,['kind','max_length','min','max'],['kind']) || !['text','number'].includes(String(dialog.input.kind)))) return failure('invalid_payload','Invalid dialog input');
      if(is_record(dialog.input)){
        const input=dialog.input;
        if(['min','max','max_length'].some(name=>input[name]!==undefined&&typeof input[name]!=='number')||input.max_length!==undefined&&(!Number.isSafeInteger(input.max_length)||(input.max_length as number)<0||(input.max_length as number)>16384)||typeof input.min==='number'&&typeof input.max==='number'&&input.min>input.max)return failure('invalid_payload','Invalid dialog numeric constraints');
      }
      const scoped = { ...dialog, id: `${scope.session_id}:${dialog.id}` } as unknown as DialogDefinition;
      effects.push({ kind: 'dialog_request', key, dialog: scoped });
      return { ok: true, value: { effects, opened_dialog: dialog.id } };
    }
    case 'dialog.close': {
      if (!allowed(['dialog_id','result'], ['dialog_id']) || typeof payload.dialog_id !== 'string' || !scope.dialogs.has(payload.dialog_id)) return failure('invalid_handle', 'Dialog is foreign or retired');
      action({ kind: 'close_dialog', dialog_id: `${scope.session_id}:${payload.dialog_id}`, ...(payload.result === undefined ? {} : { result: payload.result }) });
      return { ok: true, value: { effects, closed_dialog: payload.dialog_id } };
    }
    case 'state.get': case 'state.set': {
      const set = request.operation === 'state.set';
      if (!allowed(set ? ['key','value'] : ['key']) || typeof payload.key !== 'string' || !/^[a-zA-Z0-9_.-]{1,128}$/.test(payload.key)) return failure('invalid_payload', 'Invalid state request');
      const state_key = `${scope.package_id}/${scope.plugin_id}/${payload.key}`;
      effects.push({ kind: 'state_request', key, session_id: scope.session_id, operation: set ? 'set' : 'get', state_key, ...(set ? { value: payload.value } : {}) }); break;
    }
    case 'machine.request': {
      if (!allowed(['intent'])) return failure('invalid_payload', 'Machine request fields');
      const intent = machine_intent(payload.intent); if (!intent.ok) return intent;
      effects.push({ kind: 'machine_request', key, intent: intent.value, origin: { service: 'plugin', session_id: scope.session_id, plugin_id: scope.plugin_id } }); break;
    }
    case 'sound.play': {
      if (!allowed(['asset','tone'], []) || (payload.asset === undefined) === (payload.tone === undefined)) return failure('invalid_payload', 'Exactly one sound source');
      if (payload.asset !== undefined && !valid_asset_path(payload.asset)) return failure('invalid_path', 'Invalid sound asset');
      if (payload.tone !== undefined && (!is_record(payload.tone) || !fields(payload.tone,['frequency_hz','duration_ms'],['frequency_hz','duration_ms']) || typeof payload.tone.frequency_hz !== 'number' || payload.tone.frequency_hz < 20 || payload.tone.frequency_hz > 20000 || typeof payload.tone.duration_ms !== 'number' || payload.tone.duration_ms < 1 || payload.tone.duration_ms > 10000)) return failure('invalid_payload', 'Invalid bounded tone');
      effects.push({ kind: 'sound_request', key, ...(payload.asset ? { asset: { package_revision: scope.package_revision, path: payload.asset as string } as AssetReference } : { tone: payload.tone as unknown as Tone }) }); break;
    }
    case 'asset.read': {
      if (!allowed(['path','offset','length','encoding']) || !valid_asset_path(payload.path) || !Number.isSafeInteger(payload.offset) || (payload.offset as number) < 0 || !Number.isSafeInteger(payload.length) || (payload.length as number) < 1 || (payload.length as number) > limits.asset_bytes || (payload.offset as number)>Number.MAX_SAFE_INTEGER-(payload.length as number) || !['bytes','utf8'].includes(String(payload.encoding))) return failure('invalid_payload', 'Invalid asset slice');
      // Canonical extension carries offset/encoding; the platform must not read an entire asset for a slice.
      effects.push({ kind: 'read_plugin_asset', key, asset: { package_revision: scope.package_revision, path: payload.path }, max_bytes: payload.length as number, offset: payload.offset as number, encoding: payload.encoding as 'bytes'|'utf8' }); break;
    }
    case 'lifecycle.finish': {
      if (!allowed(['result'], [])) return failure('invalid_payload', 'Finish fields');
      return { ok: true, value: { effects, finish: payload.result ?? null } };
    }
  }
  return { ok: true, value: { effects } };
}
