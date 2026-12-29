import type { Result, ScError } from '@smoothie-control/contracts';
import type { BrowserApplicationConfig, PackageSelection } from './types';
import { failure, success, boundary_error } from '../result';

interface InterfaceSelectionLookup { start_timer?: number; lookup_timer?: number }
interface LookupPorts {
    config: Pick<BrowserApplicationConfig, 'window' | 'interface_source'>;
    is_closed(): boolean;
    selecting(): boolean;
    publish(message: string): void;
    select_package(selection: PackageSelection): Promise<Result<void>>;
    report(service: string, operation: string, error: ScError): void;
}

/** A lookup owns timers and the returned source until handoff to package activation. */
export function create_interface_lookup({ config, is_closed, selecting, publish, select_package, report }: LookupPorts) {
  let interface_selection: InterfaceSelectionLookup | undefined;
  /** Retire only this lookup; late completions cannot release a newer operation's lock. */
  function retire_interface_lookup(operation:InterfaceSelectionLookup):void{
   if(operation.start_timer!==undefined)config.window.clearTimeout(operation.start_timer);
   if(operation.lookup_timer!==undefined)config.window.clearTimeout(operation.lookup_timer);
   if(interface_selection===operation)interface_selection=undefined;
  }
  /** Defer package replacement until dispatch ends; bound source lookup separately from package activation. */
  let interface_source=config.interface_source;
  function request_interface_selection(family:string):Result<void>{
   if(is_closed())return failure('disposed','Browser application is closed.',false);
   if(!interface_source)return failure('interface_unavailable','Interface selection is unavailable.',false);
   if(selecting()||interface_selection)return failure('package_busy','An interface selection is already in progress.');
   const operation:InterfaceSelectionLookup={};interface_selection=operation;
   operation.start_timer=config.window.setTimeout(()=>{
    operation.start_timer=undefined;
    operation.lookup_timer=config.window.setTimeout(()=>{
     if(interface_selection!==operation||is_closed())return;
     retire_interface_lookup(operation);
     const message='Interface source lookup timed out. Try again.';
     publish(message);
     report('package','interface_source',{code:'interface_source_timeout',message,retryable:true});
    },30000);
    void resolve_interface_selection(family,operation).catch(error=>{
     if(interface_selection!==operation||is_closed())return;
     retire_interface_lookup(operation);
     const failure=boundary_error(error,'Select interface');
     publish(failure.message);
     report('package','interface_select',failure);
    });
   },0);
   return success(undefined);
  }
  /** Ignore retired lookups, dispose their late sources, and let package activation own its own lifecycle. */
  async function resolve_interface_selection(family:string,operation:InterfaceSelectionLookup):Promise<void>{
   if(is_closed()||interface_selection!==operation)return;
   const source=await interface_source!(family);
   if(is_closed()||interface_selection!==operation){if(source.ok)source.value.dispose();return;}
   retire_interface_lookup(operation);
   if(!source.ok){publish(source.error.message);report('package','interface_source',source.error);return;}
   const selected=await select_package({kind:'source',source:source.value});
   if(!selected.ok)publish(selected.error.message);
  }

  return {
    request: request_interface_selection,
    get busy(): boolean { return interface_selection !== undefined; },
    set_source(source: BrowserApplicationConfig['interface_source']): void { interface_source = source; },
    dispose(): void { if (interface_selection) retire_interface_lookup(interface_selection); },
  };
}
