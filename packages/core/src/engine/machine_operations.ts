// Ours
import type {
    AuthorizationPort, HostGrantRef, MachineConfig, MachineEffect, MachineEvent, MachineIntent,
    MachineService, MachineSnapshot, Origin, Result
} from "@smoothie-control/contracts";
import { install_machine_callback, invoke_engine } from "./engine_module.ts";

type Point = readonly [number, number, number];
interface ProbeIdentity {
    readonly machine: string;
    readonly session: number;
    readonly epoch: number;
    readonly configuration: number;
    readonly tool: number;
    readonly calibration: number;
}
/** Trusted evidence in machine millimetres. Times use the machine service clock. */
export interface ProbeFacts extends ProbeIdentity {
    readonly observed_at: number;
    readonly deadline: number;
    readonly minimum: Point;
    readonly maximum: Point;
    readonly reference: Point;
    readonly feed_limit: number;
    readonly margin: number;
    readonly shaft_radius: number;
    readonly ball: number;
    readonly vertical_correction: number;
    readonly surface_z: number;
    readonly scan_extent: number;
    readonly floor_z: number;
    readonly runout: number;
    readonly bore_tolerance: number;
    readonly pitch_error: number;
    readonly angle_error: number;
    readonly pad_diameter: number;
    readonly tool_reference?: number;
    readonly homed: boolean;
    readonly interlocked: boolean;
    readonly spindle_off: boolean;
    readonly laser_off: boolean;
    readonly selected_input: boolean;
    readonly tool_seated: boolean;
    readonly qualified_clear: boolean;
    readonly solid_stock: boolean;
    readonly swept_clear: boolean;
    readonly entry_verified: boolean;
    readonly setter: boolean;
    readonly lateral: boolean;
    readonly index_degrees?: 0 | 180;
    readonly indexable: boolean;
    readonly exchange: boolean;
}
interface Clearance extends ProbeIdentity {
    readonly kind: "clearance";
    readonly run: number;
    readonly from: Point;
    readonly target: Point;
    readonly requested_tool: number;
    readonly index_degrees: number;
    readonly stage: "transfer" | "descend" | "search" | "withdraw" | "return_anchor" | "lift" | "index" | "exchange";
    readonly sample: boolean;
    readonly feed: number;
}
interface RackRequest {
    readonly kind: "rack";
    readonly snapshot: MachineSnapshot;
    readonly now_ms: number;
}
interface Observation {
    readonly kind: "observe";
    readonly routine: string;
    readonly snapshot: MachineSnapshot;
    readonly now_ms: number;
}
/** The host supplies independent evidence. Screen data cannot install or change this port. */
export interface ProbeQualification {
    rack?(request: RackRequest): {identity:string; occupied:boolean; clamped:boolean; selected:boolean} | undefined;
    supports(session: number, routine: string): boolean;
    observe(request: Observation): ProbeFacts | undefined;
    approves(request: Clearance): boolean;
}
export type MachineCallback =
    | {kind: "authorize"; grant: HostGrantRef; origin: Origin; intent: MachineIntent; now_ms: number}
    | {kind: "supports"; session: number; routine: string}
    | Observation | Clearance | RackRequest;

const ports = new Map<number, {authorization: AuthorizationPort; probe: ProbeQualification}>();
let next_handle = 1;
install_machine_callback((handle, request) => {
    const host = ports.get(handle);
    if (!host) return undefined;
    switch (request.kind) {
        case "authorize": {
            const result = host.authorization.authorize(request.grant, request.origin, request.intent, request.now_ms);
            return result.ok ? result.value : undefined;
        }
        case "supports": return {supported: host.probe.supports(request.session, request.routine)};
        case "rack": return host.probe.rack?.(request);
        case "observe": return host.probe.observe(request);
        case "clearance": return {approved: host.probe.approves(request)};
    }
});

/** Own the complete controller channel in C++ so other requests cannot interleave with a probe cycle. */
export function create_probing_machine(config: MachineConfig, probe: ProbeQualification): Result<MachineService> {
    const handle = next_handle++;
    const { authorization_port, ...settings } = config;
    const created = invoke_engine<Result<boolean>>("machine_create", {handle, ...settings});
    if (!created.ok) return created;
    ports.set(handle, {authorization: authorization_port, probe});
    let dispatching = false;
    return {ok: true, value: {
        /** A dispatch owns its synchronous host callbacks until all effects have been returned. */
        dispatch(event: MachineEvent): Result<readonly MachineEffect[]> {
            if (dispatching || !ports.has(handle)) return {ok: false, error: {
                code: dispatching ? "busy" : "disposed", message: "Machine channel unavailable", retryable: false
            }};
            dispatching = true;
            try {
                return invoke_engine("machine_dispatch", {handle, event});
            } finally {
                dispatching = false;
            }
        },
        /** The application drains shutdown effects before releasing its transport. */
        dispose(): void {
            if (dispatching || !ports.delete(handle)) return;
            invoke_engine("machine_dispose", {handle});
        }
    }};
}
