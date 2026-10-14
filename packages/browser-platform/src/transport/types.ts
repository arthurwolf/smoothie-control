import type { MachineEvent, RequestKey, Result, TransportConfig, TransportLimits } from '@smoothie-control/contracts';
export interface SerialPortFacade { readonly readable:ReadableStream<Uint8Array>|null; readonly writable:WritableStream<Uint8Array>|null; open(options:{baudRate:number}):Promise<void>; close():Promise<void>; }
export interface SerialFacade { requestPort():Promise<SerialPortFacade>; getPorts():Promise<SerialPortFacade[]>; addEventListener(type:'disconnect',listener:EventListener):void; removeEventListener(type:'disconnect',listener:EventListener):void; }
export interface BrowserTransportEnvironment { readonly fetch:typeof fetch; readonly create_websocket:(url:string)=>WebSocket; readonly origin:string; readonly secure_context:boolean; readonly serial?:SerialFacade; }
export interface TransportContext { readonly limits:TransportLimits; readonly emit:(event:MachineEvent)=>Result<void>; readonly now_ms:()=>number; }
export interface RawTransport { open(key:RequestKey,config:TransportConfig):Promise<Result<void>>; write(key:RequestKey,bytes:Uint8Array):Promise<void>; close(key:RequestKey):Promise<void>; dispose():Promise<void>; }
