import { Effect } from "/home/arthur/dev/ai/model-scanner/node_modules/effect/dist/index.js";
import { KiloGateway, UnsupportedImageInputError, type GatewayAttempt } from "/home/arthur/dev/ai/model-scanner/src/adapters/kilo";
import { load_paid_proxies } from "/home/arthur/dev/ai/model-scanner/src/adapters/money";

const MUSE = "meta/muse-ember-1.1:free";
const FREE_ROUTER = "kilo-auto/free";
export const REVIEW_MODELS = [
    MUSE,
    "nvidia/nemotron-3.5-super-vl:free",
    FREE_ROUTER,
] as const;

export type ReviewModel = typeof REVIEW_MODELS[number];
// Screen reviews on free models often need minutes; the adapter's 90 s default cuts them off.
const REVIEW_TIMEOUT_MS = 300_000;
export const REVIEW_REQUEST_SETTINGS = { route: "chat/completions", temperature: 0 } as const;

interface Problem {
    location: string;
    evidence: string;
    impact: "high" | "medium" | "low";
}

interface Improvement {
    location: string;
    change: string;
    benefit: string;
}

export interface ModelFindings {
    case_id: string;
    problems: Problem[];
    improvements: Improvement[];
}

interface ReviewInput {
    case_id: string;
    prompt: string;
    context: string;
    image: Uint8Array;
}

interface ResponseMetadata {
    returned_model: string | null;
    usage: unknown;
    raw: string;
    finish_reason: string | null;
}

interface InvalidReply extends ResponseMetadata {
    error: string;
}

type DirectReviewOutcome =
    | ({ status: "ok"; findings: ModelFindings; previous_invalid_replies?: readonly InvalidReply[] } & ResponseMetadata)
    | ({ status: "invalid"; previous_invalid_replies?: readonly InvalidReply[] } & InvalidReply)
    | { status: "unavailable"; error: string; previous_invalid_replies?: readonly InvalidReply[] };

export type ReviewOutcome = DirectReviewOutcome & {
    fallback?: { route: typeof FREE_ROUTER; reason: string };
};

/** Validate the reply without silently converting a malformed reply into a clean screen. */
export function decode_findings(raw: string, case_id: string): ModelFindings {
    const trimmed = raw.trim().replace(/^```(?:json)?\s*|\s*```$/gi, "");
    const parsed = JSON.parse(trimmed) as Partial<ModelFindings> | null;
    const is_text = (value: unknown): value is string => typeof value === "string" && Boolean(value.trim());
    if (parsed?.case_id !== case_id || !Array.isArray(parsed.problems) || !Array.isArray(parsed.improvements) ||
        parsed.problems.length > 3 || parsed.improvements.length > 3) {
        throw Error("Review did not contain the requested case and two bounded findings lists");
    }
    for (const item of parsed.problems) {
        if (!item || !is_text(item.location) || !is_text(item.evidence) || !["high", "medium", "low"].includes(item.impact)) {
            throw Error("A visible problem is missing valid location, evidence or impact");
        }
    }
    for (const item of parsed.improvements) {
        if (!item || !is_text(item.location) || !is_text(item.change) || !is_text(item.benefit)) {
            throw Error("An improvement is missing valid location, change or benefit");
        }
    }
    return { case_id, problems: parsed.problems, improvements: parsed.improvements };
}

/** Send each request using the scanner's rotating Money paid proxies. */
export async function create_review_gateway(log: (event: GatewayAttempt) => void) {
    const proxies = await load_paid_proxies();
    return review_with_gateway(
        new KiloGateway(proxies, fetch, { record: log }),
        new KiloGateway(proxies, fetch, { record: event => log({ ...event, model: MUSE }) }),
    );
}

export function review_with_gateway(gateway: Pick<KiloGateway, "request">, fallback_gateway = gateway) {
    async function review(model: ReviewModel, input: ReviewInput, transport = gateway): Promise<DirectReviewOutcome> {
        const invalid_replies: InvalidReply[] = [];
        const request = transport.request(REVIEW_REQUEST_SETTINGS.route, {
            model,
            temperature: REVIEW_REQUEST_SETTINGS.temperature,
            messages: [
                { role: "system", content: input.prompt },
                { role: "user", content: [
                    { type: "text", text: input.context },
                    { type: "image_url", image_url: { url: "data:image/png;base64," + Buffer.from(input.image).toString("base64") } },
                ] },
            ],
        }, REVIEW_TIMEOUT_MS);
        for (let attempt = 1; attempt <= 4; attempt++) {
            try {
                const outcome = await Effect.runPromise(Effect.match(request, {
                    onFailure: error => ({ ok: false as const, error }),
                    onSuccess: value => ({ ok: true as const, value }),
                }));
                if (!outcome.ok) throw outcome.error;
                const payload = outcome.value as {
                    model?: string;
                    usage?: unknown;
                    choices?: { message?: { content?: string }; finish_reason?: string }[];
                };
                const choice = payload.choices?.[0];
                const raw = choice?.message?.content ?? "";
                const metadata: ResponseMetadata = {
                    raw, returned_model: payload.model ?? null, usage: payload.usage ?? null,
                    finish_reason: choice?.finish_reason ?? null,
                };
                try {
                    return {
                        ...metadata, status: "ok", findings: decode_findings(raw, input.case_id),
                        previous_invalid_replies: invalid_replies.length ? invalid_replies : undefined,
                    };
                } catch (error) {
                    const invalid = { ...metadata, error: String(error) };
                    if (attempt < 4 && invalid_replies.length === 0) {
                        invalid_replies.push(invalid);
                        continue;
                    }
                    return { ...invalid, status: "invalid", previous_invalid_replies: invalid_replies };
                }
            } catch (error) {
                // The free router sometimes picks a text-only model, which rejects the image with HTTP 400.
                if (model === FREE_ROUTER && attempt < 4 &&
                    (error instanceof UnsupportedImageInputError || /\bKilo HTTP 400\b/.test(String(error)))) continue;
                return {
                    status: "unavailable", error: String(error),
                    previous_invalid_replies: invalid_replies.length ? invalid_replies : undefined,
                };
            }
        }
        throw Error("Gateway attempts were exhausted");
    }

    return async (model: ReviewModel, input: ReviewInput, activity?: (message: string) => void): Promise<ReviewOutcome> => {
        const primary = await review(model, input);
        if (model !== MUSE || primary.status !== "unavailable" ||
            !/\bKilo HTTP (?:429|503)\b/i.test(primary.error)) return primary;
        activity?.("Muse Ember overloaded · awaiting Kilo Auto");
        const fallback = await review(FREE_ROUTER, input, fallback_gateway);
        return { ...fallback, fallback: { route: FREE_ROUTER, reason: primary.error } };
    };
}
