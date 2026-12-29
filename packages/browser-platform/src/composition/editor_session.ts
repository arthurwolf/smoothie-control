import type { ComponentRegistry, MachineSnapshot, RenderFrame, Result, RuntimeSnapshot, ScError, ThemeTokens } from '@smoothie-control/contracts';
import { decode_screen, normalize_content_path, type ScreenAiEditTarget } from '@smoothie-control/core';
import type { BrowserApplicationConfig } from './types';
import type { ServiceEvent } from './event_pump';
import { failure, success, boundary_error } from '../result';
import { ScreenAiEditController } from '../content/screen_ai_edit_controller';
import { build_screen_ai_preview } from '../content/screen_ai_preview';
import type { ScreenEditService } from '../content/screen_edit_service';
import { AssetCache } from '../render/asset_cache';
import type { TextMeasurement } from '../render/text_measurement';
import { SceneRenderer } from '../render/scene_renderer';

interface EditorPorts {
    config: BrowserApplicationConfig;
    screen_edits: ScreenEditService;
    component_registry: ComponentRegistry;
    measurement: TextMeasurement;
    snapshot(): RuntimeSnapshot;
    frame(): RenderFrame | undefined;
    machine(): MachineSnapshot | undefined;
    theme(): ThemeTokens;
    is_closed(): boolean;
    invalidate_graph(): void;
    report(service: string, operation: string, error: ScError): void;
    enqueue(event: ServiceEvent): Result<void>;
    notify(): void;
}

/** One active editor per application. Late captures must never replace a newer session. */
export function create_editor_session(ports: EditorPorts) {
  const { config, screen_edits, component_registry, measurement, is_closed, report, enqueue, notify } = ports;
  let generation = 0;
  let active_ai_editor: {target:ScreenAiEditTarget; controller:ScreenAiEditController}|undefined;
  const current_edit_target=(target:ScreenAiEditTarget):boolean=>{
   const visible=ports.snapshot();
   return !is_closed()&&visible.session_id===target.session_id&&visible.screen_instance_id===target.screen_instance_id&&
    visible.interface_id===target.interface_id&&visible.screen_path===target.path;
  };
  /** Capture the live screen and compose local-only preview and publication ports. */
  async function open_ai_editor(target:ScreenAiEditTarget):Promise<void>{
   const host=config.screen_ai_editor;
   if(!host||!current_edit_target(target))return;
   const attempt=++generation;
   const captured=await screen_edits.capture_ai_edit(target);
   if(attempt!==generation||!current_edit_target(target))return;
   if(!captured.ok){report('platform','screen_ai_edit',captured.error);return;}
   // The core emits the editor request while returning from the context-menu screen.
   const original_frame=ports.frame();
   const machine_snapshot=ports.machine();
   if(!original_frame||original_frame.screen_instance_id!==target.screen_instance_id){
    report('platform','screen_ai_edit',{code:'edit_stale',message:'The original screen is no longer available to compare.',retryable:true});
    return;
   }
   const arguments_:Record<string,string>=Object.create(null);
   for(const [name,value] of Object.entries(target.parameters))if(typeof value==='string')arguments_[name]=value;
   const parameterized=Object.keys(arguments_).length>0;
   const declaration=parameterized ? decode_screen(captured.value.base,config.limits,target.path,{registry:component_registry}) : undefined;
   if(declaration&&!declaration.ok){report('platform','screen_ai_edit',declaration.error);return;}
   const refresh=():void=>{
    ports.invalidate_graph();
    if(current_edit_target(target)){
     const queued=enqueue({service:'core',event:{kind:'reload_edited_screen',session_id:target.session_id,screen_instance_id:target.screen_instance_id,now_ms:config.now_ms()}});
     if(!queued.ok)report('core','reload_edited_screen',queued.error);
    }
    notify();
   };
   const opened=ScreenAiEditController.open_captured(target,captured.value,{
    is_current:current_edit_target,
    generate:(origin,attempt,signal)=>host.generate(origin,attempt,signal,original_frame.viewport),
    saved:refresh,
    preview:async(original,candidate,scope)=>build_screen_ai_preview({
     path:target.path,original,candidate,arguments:arguments_,
     render_baseline:scope==='all_versions'&&(parameterized||captured.value.base_sha256!==target.content_sha256),
     environment:{
      config:{viewport:original_frame.viewport,limits:config.limits,theme:original_frame.theme_tokens??ports.theme(),measurement_port:measurement,...(config.locale?{locale:config.locale}:{})},
      registry:component_registry,registry_sha256:typeof host.registry_sha256==='function'?await host.registry_sha256():host.registry_sha256,...(machine_snapshot?{machine:machine_snapshot}:{}),
      read_local:async path=>{
       const normalized=normalize_content_path(path);if(!normalized.ok)return normalized;
       const file=await config.database.content_files.get([target.interface_id,normalized.value]);
       return file?success(file.bytes):failure('content_missing','A local preview dependency is unavailable.');
      },
     },
    }),
   });
   if(!opened.ok){report('platform','screen_ai_edit',opened.error);return;}
   active_ai_editor?.controller.close();
   active_ai_editor={target,controller:opened.value};
   try {
    host.show({target,controller:opened.value,original_frame,parameters:declaration?.value.parameters,stale_override:captured.value.stale_override,
     saved_override_count:captured.value.saved_override_count,
     paint:(surface,frame)=>{
      const preview_assets=new AssetCache({
       generation:id=>config.content_files.generation(id),
       read:async(_id,path,max_bytes,signal)=>{
        const normalized=normalize_content_path(path);if(!normalized.ok)return normalized;
        const row=await config.database.content_files.get([target.interface_id,normalized.value]);
        if(signal?.aborted)return failure('cancelled','Preview asset read cancelled.');
        return row&&row.bytes.byteLength<=max_bytes?success(row.bytes):failure('content_missing','Local preview asset unavailable.');
       },
      },config.decode_image,config.object_urls,config.package_limits.max_decoded_pixels,()=>undefined);
      const painter=new SceneRenderer(surface,preview_assets,frame.theme_tokens??ports.theme(),error=>report('renderer','screen_ai_preview',error),
       config.limits.max_nodes,config.limits.max_draw_primitives,undefined,measurement);
      surface.inert=true;
      const cleanup=()=>{painter.dispose();preview_assets.dispose();};
      const painted=painter.render(frame);
      if(!painted.ok){cleanup();return painted;}
      return success(cleanup);
     },
     undo:async(scope,edit_id)=>{
      const result=await captured.value.undo(scope,edit_id);
      if(result.ok)refresh();
      return result;
     }});
   } catch(error) {
    opened.value.close();active_ai_editor=undefined;
    report('platform','screen_ai_edit',boundary_error(error,'Show screen editor'));
   }
  }

  function close(): void {
    generation++;
    const active = active_ai_editor;
    active_ai_editor = undefined;
    active?.controller.close();
  }
  return {
    open: open_ai_editor,
    close,
    reconcile(): void {
      if (active_ai_editor && !current_edit_target(active_ai_editor.target)) close();
    },
  };
}
