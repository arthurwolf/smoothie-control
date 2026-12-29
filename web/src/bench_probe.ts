// Ours
import type { ConnectionSelection } from '@smoothie-control/browser-platform';
import type { MachineProfile, MachineSnapshot } from '@smoothie-control/contracts';
import type { ProbeQualification } from '@smoothie-control/core';

type Point = readonly [number, number, number];
interface Reading {
    age: number;
    tool: number;
    position: Point;
    assembly: string;
    generation: number;
    configuration: number | null;
    epoch: number;
    stock: string;
    version: number;
    top: number;
    floor: number;
    bounds: readonly [number, number, number, number];
    rack_limit: number;
    cutter?: { length: number; radius: number };
    pad?: { x: number; y: number; top: number; radius: number };
    probe_active: boolean;
}
interface Dock {
    cutter_pickup?: boolean;
    stock_probe: boolean;
    setter: boolean;
    endpoint: string;
    session: string;
    board: string;
    axes: readonly {id:string; min:number; max:number; max_feed_rate:number}[];
    pin: string;
    inverted: boolean;
    rack?(): {age:number; position:Point; identity:string; occupied:boolean; clamped:boolean; selected:boolean} | undefined;
    observation(): Reading | undefined;
    refresh(): Promise<void>;
}
interface PanelFrame extends Pick<Element,'isConnected'> { smoothie_bench_probe?: Dock }
const SETTER = new Set(['tool_length','tool_wear','breakage_check']);
const STOCK = new Set(['x_edge','y_edge','outside_corner','z_surface','edge_angle','part_presence',
    'box_centre','stock_envelope','outside_width','rotated_rectangle','surface_map','surface_inclination','repeatability']);

/** Only the visible same-origin Bench dock installs this read-only port.
 * Replacing the frame or the workshop session invalidates existing grants.
 */
export function bench_connection(base: ConnectionSelection, frame: PanelFrame | null): ConnectionSelection {
    const dock = frame?.smoothie_bench_probe;
    const profile = base.profile;
    if (!dock || !frame?.isConnected || typeof dock.board !== 'string' || !dock.board.trim() ||
        typeof dock.session !== 'string' || !dock.session.trim() ||
        typeof dock.stock_probe !== 'boolean' || typeof dock.setter !== 'boolean' ||
        (!dock.stock_probe && !dock.setter) ||
        profile.transport.kind !== 'websocket' || dock.endpoint !== profile.transport.url ||
        profile.firmware_generation !== 'v2' || !base.allowed_intents.includes('stop') ||
        !base.allowed_intents.includes('jog') || !Array.isArray(dock.axes) || dock.axes.length !== 3 ||
        !/^P[A-K](?:[0-9]|1[0-5])$/.test(dock.pin) || dock.inverted !== false ||
        typeof dock.observation !== 'function' || typeof dock.refresh !== 'function') return base;
    const axes = ['x','y','z'].map(id => dock.axes.find(axis => axis?.id === id));
    if (axes.some(axis => !axis || profile.axis_map[axis.id] !== axis.id.toUpperCase() ||
        !Number.isFinite(axis.min) || !Number.isFinite(axis.max) || axis.min >= axis.max ||
        !Number.isFinite(axis.max_feed_rate) || axis.max_feed_rate <= 0)) return base;
    const minimum: Point = [axes[0]!.min,axes[1]!.min,axes[2]!.min];
    const maximum: Point = [axes[0]!.max,axes[1]!.max,axes[2]!.max];
    const feed_limit = Math.min(180,...dock.axes.map(a => a.max_feed_rate));
    const machine = 'bench-'+dock.board;
    const {board,session:workshop,endpoint,pin,stock_probe,setter:has_setter,cutter_pickup,rack,observation,refresh}=dock;
    const limits=dock.axes.map(({id,min,max,max_feed_rate})=>({id,min,max,max_feed_rate}));
    // Do not renew a grant if a dock changes in place and then reverts.
    let retired=false;
    const bound = (): boolean => {
        if (retired) return false;
        retired = frame.smoothie_bench_probe !== dock || !frame.isConnected ||
            dock.session!==workshop || dock.board!==board || dock.endpoint!==endpoint ||
            dock.pin!==pin || dock.inverted!==false || dock.stock_probe!==stock_probe ||
            dock.setter!==has_setter || dock.cutter_pickup!==cutter_pickup ||
            dock.rack!==rack || dock.observation!==observation || dock.refresh!==refresh ||
            !Array.isArray(dock.axes) || dock.axes.length!==limits.length ||
            limits.some((limit,index)=>{
                const axis=dock.axes[index];
                return !axis || axis.id!==limit.id || axis.min!==limit.min ||
                    axis.max!==limit.max || axis.max_feed_rate!==limit.max_feed_rate;
            });
        return !retired;
    };
    // The dock measures age from its refresh request. The status bytes may
    // have arrived earlier, while another observation was being collected.
    let queued_ms = 0;
    const fresh = (age:number):boolean => Number.isFinite(age) && age >= 0 && age + queued_ms < 750;
    const read = (): Reading | undefined => {
        const sample = bound() ? dock.observation() : undefined;
        // JSON arrays collapse undefined and non-finite numbers to null.
        // Reject incomplete identity before comparing it with a previous grant.
        if (!sample || typeof sample.assembly !== 'string' || !sample.assembly.trim() ||
            typeof sample.stock !== 'string' || !sample.stock.trim() || !Number.isSafeInteger(sample.tool) ||
            ![sample.generation,sample.configuration,sample.epoch,sample.version].every(value =>
                value !== null && Number.isSafeInteger(value) && value >= 0) ||
            !Array.isArray(sample.position) || !Array.isArray(sample.bounds) ||
            sample.tool <= 0 || ![sample.age, sample.top, sample.floor, sample.rack_limit,
                ...sample.position, ...sample.bounds].every(Number.isFinite) ||
            !fresh(sample.age) || sample.top <= sample.floor ||
            sample.position.length !== 3 || sample.bounds.length !== 4 ||
            sample.bounds[0] >= sample.bounds[1] || sample.bounds[2] >= sample.bounds[3] ||
            typeof sample.probe_active !== 'boolean') return;
        return {...sample,age:sample.age+queued_ms};
    };
    let identity = '';
    let revision = 0;
    let session = 0;
    const fingerprint = (sample: Reading): string => JSON.stringify([dock.session,sample.generation,
        sample.configuration,sample.epoch,sample.stock,sample.version,sample.assembly,sample.tool,
        sample.bounds,sample.top,sample.floor,sample.rack_limit,sample.pad,sample.cutter]);
    const pickup = (dock.cutter_pickup ? dock.setter : dock.stock_probe) &&
        typeof dock.rack === 'function' && base.allowed_intents.includes('set_tool');
    /** Compare independent simulator feedback with this status frame. */
    function matches(snapshot:MachineSnapshot, position:Point):boolean {
        if (snapshot.connection_state !== 'connected' || snapshot.machine_state !== 'Idle' ||
            !snapshot.status_machine_axes || !Array.isArray(position) || position.length !== 3) return false;
        return ['x','y','z'].every((id,i)=>{
            const axis = snapshot.status_machine_axes![id];
            return axis?.validity === 'known' && axis.unit === 'mm' && typeof axis.value === 'number' &&
                Number.isFinite(position[i]) &&
                Math.abs(axis.value-position[i]!) <= .01;
        });
    }
    const qualification: ProbeQualification = {
        rack: ({snapshot,now_ms}) => {
            const sample = pickup && bound() ? dock.rack?.() : undefined;
            if (!sample || !fresh(sample.age) || !(sample.age + queued_ms <= now_ms) ||
                !matches(snapshot,sample.position) || snapshot.probe !== 'open') return;
            const {identity,occupied,clamped,selected} = sample;
            if (typeof identity !== 'string' || !identity.trim() || typeof occupied !== 'boolean' ||
                typeof clamped !== 'boolean' || typeof selected !== 'boolean') return;
            return {identity,occupied,clamped,selected};
        },
        supports: (_,routine) => bound() && ((dock.stock_probe && STOCK.has(routine)) || (dock.setter && SETTER.has(routine))),
        observe: ({snapshot,now_ms,routine}) => {
            const sample = read();
            if (!sample || sample.age > now_ms || !matches(snapshot,sample.position) ||
                snapshot.probe !== (sample.probe_active ? 'triggered' : 'open')) return;
            const setter = SETTER.has(routine);
            const pad = sample.pad;
            const cutter = sample.cutter;
            if (setter) {
                if (!dock.setter || !pad || !cutter || pad.radius !== 8 ||
                    ![pad.x,pad.y,pad.top].every(Number.isFinite) ||
                    !(cutter.length >= 34 && cutter.length <= 50 && cutter.radius > 0 && cutter.radius <= 6) ||
                    !outside_stock(sample,[pad.x,pad.y,pad.top],pad.radius+.2)) return;
            } else if (!dock.stock_probe || !STOCK.has(routine) || cutter) return;
            const key = fingerprint(sample);
            session = snapshot.session_id;
            if (identity !== key) { revision++; identity = key; }
            return {machine,session:snapshot.session_id,configuration:revision,epoch:revision,
                tool:sample.tool,calibration:revision,observed_at:Math.floor(now_ms-sample.age),
                deadline:now_ms+1800000,minimum,maximum,feed_limit,
                reference:setter && pad ? [pad.x,pad.y,pad.top-30] : [0,0,0],
                margin:.2,shaft_radius:.4,ball:1,vertical_correction:0,
                surface_z:sample.top,scan_extent:50,floor_z:sample.floor,
                runout:0,bore_tolerance:0,pitch_error:0,angle_error:0,pad_diameter:setter && pad ? 2*pad.radius : 0,
                ...(cutter ? {tool_reference:cutter.length} : {}),
                homed:true,interlocked:true,spindle_off:true,laser_off:true,selected_input:true,
                tool_seated:true,qualified_clear:true,solid_stock:true,swept_clear:true,
                entry_verified:false,setter,lateral:false,indexable:false,exchange:false};
        },
        approves: leg => {
            const sample = read();
            if (!sample || fingerprint(sample) !== identity || leg.session !== session ||
                leg.epoch !== revision || leg.calibration !== revision ||
                leg.machine !== machine || leg.tool !== sample.tool || leg.configuration !== revision ||
                !(leg.feed > 0 && leg.feed <= feed_limit) || leg.stage === 'exchange' || leg.stage === 'index') return false;
            const [x0,x1,y0,y1] = sample.bounds;
            const clear = ([x,y,z]: Point): boolean => z > sample.top+1.1 ||
                x < x0-1.1 || x > x1+1.1 || y < y0-1.1 || y > y1+1.1;
            for (const pos of [leg.from,leg.target]) {
                if (pos.some((v,i)=>!(v>=minimum[i]! && v<=maximum[i]!)) ||
                    pos[1] >= sample.rack_limit || (!sample.cutter && pos[2] < sample.floor+1.1)) return false;
            }
            if (sample.cutter) return setter_clearance(sample,leg);
            if (sample.pad && !clears_setter(leg.from,leg.target,sample.pad)) return false;
            if (leg.stage === 'transfer') return Math.min(leg.from[2],leg.target[2]) > sample.top+1.1;
            if (leg.stage === 'search') return clear(leg.from);
            if (leg.stage === 'withdraw') {
                // A clear endpoint on the far side is not a withdrawal.
                // Project the starting centre onto the cuboid. Travel along
                // the outward normal must increase clearance from the start.
                const [x,y,z]=leg.from;
                const normal=[x-Math.max(x0,Math.min(x1,x)),y-Math.max(y0,Math.min(y1,y)),Math.max(0,z-sample.top)];
                const outward=normal.reduce((sum,n,i)=>sum+n*(leg.target[i]!-leg.from[i]!),0);
                return outward>0 && clear(leg.target);
            }
            // Both ends must clear the same face. A segment between points
            // on opposite sides can pass through stock even when both pass clear().
            const [x,y,z] = leg.from;
            const [tx,ty,tz] = leg.target;
            return Math.min(z,tz) > sample.top+1.1 ||
                Math.max(x,tx) < x0-1.1 || Math.min(x,tx) > x1+1.1 ||
                Math.max(y,ty) < y0-1.1 || Math.min(y,ty) > y1+1.1;
        }
    };
    const qualified: MachineProfile = {...profile,id:machine,firmware_version:'native-experimental',
        axis_limits:Object.fromEntries(dock.axes.map(({id,...limits})=>[id,limits])),
        capabilities:{...profile.capabilities,'jog.machine_limits':true,probe_cycle:true,probe_search:true,
            probe_write:base.allowed_intents.includes('set_work_offset'),probe_fit:pickup,
            probe_fit_cutter:pickup && dock.cutter_pickup===true,
            ['probe_input.'+dock.pin]:true,'query.machine_config':true,'query.work_systems':true,
            'probe_sample.X':true,'probe_sample.Y':true,'probe_sample.Z':true,
            'probe_search.X':true,'probe_search.Y':true,'probe_search.Z':true}};
    // Keep the settings namespace between status reports. Never cache the
    // observation used by observe() or approves() to authorise a leg.
    let preference_tool:string|undefined;
    return {profile:qualified,probe_qualification:qualification,
        probe_preference_tool:()=>bound()?preference_tool:undefined,
        refresh_probe_observation:async(delay=0)=>{
            queued_ms=Infinity;
            if(!bound()||!Number.isFinite(delay)||delay<0||delay>=750){
                preference_tool=undefined;
                return;
            }
            try{
                await dock.refresh();
                queued_ms=delay;
                const sample=read();
                preference_tool=sample?JSON.stringify([dock.board,sample.tool,sample.assembly,
                    sample.cutter?.length,sample.cutter?.radius]):undefined;
            }catch(error){
                queued_ms=Infinity;
                preference_tool=undefined;
                throw error;
            }
        },
        allowed_intents:[...base.allowed_intents,'probe_cycle']};
}

/** Conservatively exclude the setter column for the full travel, including
 * between waypoints. The tip-to-collet distance on the fork mill is 30 mm.
 */
function clears_setter(from:Point, to:Point, pad:NonNullable<Reading['pad']>):boolean {
    if (![pad.x,pad.y,pad.top,pad.radius].every(Number.isFinite) || pad.radius <= 0) return false;
    const low = Math.min(from[2],to[2]);
    if (low > pad.top + 1.2) return true;
    const dx = to[0]-from[0], dy = to[1]-from[1];
    const length_squared = dx*dx+dy*dy;
    const projection = (pad.x-from[0])*dx+(pad.y-from[1])*dy;
    const t = length_squared ? Math.max(0,Math.min(1,projection/length_squared)) : 0;
    const distance = Math.hypot(from[0]+t*dx-pad.x,from[1]+t*dy-pad.y);
    return distance > pad.radius + (low+30 <= pad.top+.2 ? 20 : 1.2);
}

/** Check a cutter or pad footprint in the unrotated table frame. */
function outside_stock(sample:Reading, point:Point, radius:number):boolean {
    const [x0,x1,y0,y1] = sample.bounds;
    return point[0] < x0-radius || point[0] > x1+radius || point[1] < y0-radius || point[1] > y1+radius;
}

/** Bench models the setter as an axial point contact. The gauge plane
 * lies 30 mm above nominal tip zero. Exclude the stock for the whole
 * cutter and keep a 0.2 mm reserve inside the 2 mm pad travel.
 */
function setter_clearance(sample:Reading, leg:Parameters<ProbeQualification['approves']>[0]):boolean {
    const {pad,cutter} = sample;
    if (!pad || !cutter || leg.requested_tool !== sample.tool) return false;
    const extension = cutter.length - 30;
    const contact = pad.top + extension;
    const low = Math.min(leg.from[2],leg.target[2]);
    if (low <= -60 + extension + .2 || low < contact - 1.8) return false;
    if (leg.stage === 'transfer') return low > Math.max(pad.top,sample.top) + extension + .2;
    if (leg.from[0] !== leg.target[0] || leg.from[1] !== leg.target[1]) return false;
    if (low <= sample.top + extension + .2 && !outside_stock(sample,leg.from,cutter.radius+.2)) return false;
    if (low+30 <= sample.top+.2 && !outside_stock(sample,leg.from,20.2)) return false;
    const centred = Math.hypot(leg.from[0]-pad.x,leg.from[1]-pad.y) <= .01;
    if (leg.stage === 'search') return centred && leg.from[2] > contact && leg.target[2] < leg.from[2];
    if (leg.stage === 'withdraw') return centred && leg.target[2] > contact && leg.target[2] > leg.from[2];
    return low > contact+.2;
}
