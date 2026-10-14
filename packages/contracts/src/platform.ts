import type {Bytes,DeliveryState,RequestKey,Result} from "./common.ts";
import type {AssetReference} from "./content.ts";
import type {AssetMetrics,TextMeasureRequest,TextMetrics} from "./scene.ts";
export type TransportConfig = {readonly kind:"serial";readonly baud_rate:number;readonly port_id?:string} | {readonly kind:"http";readonly base_url:string} | {readonly kind:"websocket";readonly url:string};
export interface TransportLimits {readonly max_receive_bytes:number;readonly max_write_bytes:number;readonly max_queue_depth:number;readonly connect_timeout_ms:number;readonly read_timeout_ms:number;readonly write_timeout_ms:number;readonly max_receive_work_per_turn:number}
export interface TransportResponse {readonly status:number;readonly headers:Readonly<Record<string,string>>;readonly body:Bytes;readonly delivery_state:DeliveryState}
export interface MeasurementPort {measure_text(request:TextMeasureRequest):Result<TextMetrics>;measure_asset(reference:AssetReference):Result<AssetMetrics>}
export interface ClockPort {now_ms():number}
export interface Correlation {readonly source_service:"core"|"plugin"|"machine"|"package";readonly source_key:RequestKey;readonly child_service:"core"|"plugin"|"machine"|"platform";readonly child_key:RequestKey;readonly terminal:boolean}
