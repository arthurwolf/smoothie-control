import { COMPONENT_REGISTRY, type CoreEvent, type PackageMetadata, type Result, type RuntimeSnapshot } from '@smoothie-control/contracts';
import type { BrowserApplicationConfig } from './types';
import type { ServiceEvent } from './event_pump';
import { read_interface_graph, type InterfaceGraph } from './interface_graph';
import { failure, success } from '../result';

interface GraphPorts {
  config: BrowserApplicationConfig;
  selected(): string | undefined;
  metadata(): PackageMetadata | undefined;
  snapshot(): RuntimeSnapshot;
  selecting(): boolean;
  is_closed(): boolean;
  enqueue(event: ServiceEvent): Result<void>;
}

/** Graph reads, exports and queued jumps belong to the same content generation. */
export function create_graph_session(ports: GraphPorts) {
  const { config, is_closed, enqueue } = ports;
  let interface_graph: InterfaceGraph | undefined;
  let graph_reading: { interface_id: string; generation: number; result: Promise<Result<InterfaceGraph>> } | undefined;
  let graph_navigation: { event: Extract<CoreEvent, {kind: 'navigate'}>; interface_id: string; generation: number } | undefined;
  async function get_interface_graph():Promise<Result<InterfaceGraph>>{
   if(is_closed())return failure('disposed','Browser application is closed.',false);
   const selected_id=ports.selected();const metadata=ports.metadata();
   if(!selected_id||!metadata)return failure('no_package','Select an interface package first.',false);
   if(ports.selecting()||ports.snapshot().interface_id!==selected_id)return failure('package_busy','Interface activation is in progress.');
   if(interface_graph?.interface_id===selected_id&&interface_graph.generation===config.content_files.generation(selected_id))return success(interface_graph);
   // Callers that ask while the screens are being read share that one reading.
   const generation=config.content_files.generation(selected_id);
   if(graph_reading?.interface_id!==selected_id||graph_reading.generation!==generation){
    const reading={interface_id:selected_id,generation,result:read_interface_graph(config.content_files,selected_id,metadata,config.limits,config.registry??COMPONENT_REGISTRY).finally(()=>{if(graph_reading===reading)graph_reading=undefined;})};
    graph_reading=reading;
   }
   const result=await graph_reading.result;
   if(is_closed()||generation!==config.content_files.generation(selected_id)||ports.selecting()||ports.selected()!==selected_id||ports.snapshot().interface_id!==selected_id)return failure('stale_graph','The selected interface changed while its graph was loading.');
   if(result.ok)interface_graph=result.value;return result;
  }
  async function read_interface_screen_yaml(path:string,expected_interface_id:string):Promise<Result<Uint8Array>>{
   if(is_closed())return failure('disposed','Browser application is closed.',false);
   if(ports.selecting()||ports.selected()!==expected_interface_id||ports.snapshot().interface_id!==expected_interface_id)return failure('stale_graph','The interface changed. Reopen its graph before exporting.');
   const graph=await get_interface_graph();if(!graph.ok)return graph;
   if(graph.value.interface_id!==expected_interface_id||!graph.value.nodes.some(node=>node.path===path))return failure('unknown_screen','Choose an authored screen from the active interface graph.',false);
   const result=await config.content_files.read(expected_interface_id,path,config.limits.max_document_bytes);
   if(is_closed()||graph.value.generation!==config.content_files.generation(expected_interface_id)||ports.selecting()||ports.selected()!==expected_interface_id||ports.snapshot().interface_id!==expected_interface_id)return failure('stale_graph','The interface changed while its screen YAML was being read.');
   return result;
  }
  function navigate_interface_screen(path:string,expected_interface_id:string,mode:"push"|"replace"="replace"):Result<void>{
   if(is_closed())return failure('disposed','Browser application is closed.',false);
   if(ports.selecting()||ports.selected()!==expected_interface_id||ports.snapshot().interface_id!==expected_interface_id)return failure('stale_graph','The interface changed. Reopen its graph before navigating.');
   if(graph_navigation)return failure('navigation_busy','A graph navigation request is already queued.');
   if(interface_graph?.interface_id!==expected_interface_id||interface_graph.generation!==config.content_files.generation(expected_interface_id)||!interface_graph.nodes.some(node=>node.path===path))return failure('unknown_screen','Choose a decoded screen from the current interface graph.',false);
   const current=ports.snapshot();
   if(current.screen_path===path)return success(undefined);
   if(mode==='push'&&current.stack_depth>=config.limits.max_navigation_depth)return failure('limit_exceeded','Use Back in the preview before opening another screen.');
   const event:Extract<import('@smoothie-control/contracts').CoreEvent,{kind:'navigate'}>={kind:'navigate',target:path,mode,now_ms:config.now_ms()};
   const result=enqueue({service:'core',event});
   if(result.ok)graph_navigation={event,interface_id:expected_interface_id,generation:interface_graph.generation};return result;
  }

  return {
    get_interface_graph, read_interface_screen_yaml, navigate_interface_screen,
    invalidate(): void { interface_graph = undefined; },
    admit(event: CoreEvent): boolean {
      if (graph_navigation?.event !== event) return true;
      const { interface_id, generation } = graph_navigation;
      graph_navigation = undefined;
      return !ports.selecting() && ports.selected() === interface_id &&
        ports.snapshot().interface_id === interface_id && config.content_files.generation(interface_id) === generation;
    },
  };
}
