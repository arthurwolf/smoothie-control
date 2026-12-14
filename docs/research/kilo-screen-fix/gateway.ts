import { Effect } from "/home/arthur/dev/ai/model-scanner/node_modules/effect/dist/index.js";
import { BadAnswerError, KiloGateway } from "/home/arthur/dev/ai/model-scanner/src/adapters/kilo";
import { load_paid_proxies } from "/home/arthur/dev/ai/model-scanner/src/adapters/money";
import { homedir } from "node:os";

interface Envelope {
    model?: string;
    usage?: { prompt_tokens?: number; completion_tokens?: number };
    choices?: {message?: {content?: string}}[];
}
interface Scan {
    recommendations: {visual: string};
    models: {id:string; advertised_vision:boolean; max_output_tokens:number|null}[];
}

/** Never interpret a gateway reply as a path, operation or source fragment. */
export function decode(payload: unknown, names: string[]): {choice:string; why:string} {
    try {
        const raw = (payload as Envelope).choices?.[0]?.message?.content ?? "";
        const data = JSON.parse(raw.trim().replace(/^```(?:json)?\s*|\s*```$/gi,""));
        if (names.includes(data.choice) && typeof data.why === "string" && data.why.trim()) {
            return { choice:data.choice, why:data.why };
        }
    } catch { /* Trigger the same proxy retry as an invalid choice. */ }
    throw new BadAnswerError("Kilo invalid layout choice");
}

/** Only synthetic panel images and public design instructions cross the gateway. */
export async function connect() {
    const gateway = new KiloGateway(await load_paid_proxies());
    return async (prompt:string, images:Map<string,Buffer>) => {
        const names = [...images.keys()];
        const content = [...images].flatMap(([name,png]) => [
            {type:"text", text:name},
            {type:"image_url",image_url:{url:"data:image/png;base64,"+png.toString("base64")}},
        ]);
        const attempted = new Set<string>();
        for (;;) {
            const scan:Scan = await Bun.file(homedir()+"/.model-scanner/scan.json").json();
            const routes = [scan.recommendations.visual, "nvidia/nemotron-3.5-super-vl:free",
                "nvidia/nemotron-3-nano-omni-30b-a3b-reasoning:free","particle-ai/particle-1:free"];
            const model = routes.map(id=>scan.models.find(m=>m.id===id)).find(m=>m?.advertised_vision &&
                m.id.endsWith(":free") && m.max_output_tokens && !attempted.has(m.id));
            if (!model) throw Error("No remaining free visual route");
            attempted.add(model.id);
            try {
                const request = gateway.request("chat/completions", {
                    model:model.id, max_tokens:model.max_output_tokens, temperature:0,
                    messages:[{role:"system",content:prompt},{role:"user",content}],
                },300000,false,payload=>{decode(payload,names)});
                const payload = await Effect.runPromise(request) as Envelope;
                return {...decode(payload,names), route:model.id, model:payload.model, usage:payload.usage};
            } catch (error) {
                console.error(JSON.stringify({type:"warning",route:model.id,error:String(error)}));
            }
        }
    };
}
