import { join } from "node:path";
import { appendFile, mkdir } from "node:fs/promises";
import { Tui, format_duration, type TuiLevel } from "/home/arthur/dev/write/villainess-study/scripts/lib/tui";
import { atomic_write, has_saved_review, store_review_case, type CapturedReviewCase } from "./case-storage";
import { REVIEW_MODELS, type ReviewModel, type ReviewOutcome } from "./gateway-review";

export interface MatrixCase {
    readonly interface: string;
    readonly route: string;
    readonly source: string;
    readonly title: string;
    readonly parameters: Readonly<Record<string, string>>;
    readonly also_used_by?: readonly string[];
    readonly viewport: { readonly preset: string; readonly width: number; readonly height: number; readonly shape: "round" | "rect" };
}

export interface CaseRun {
    readonly cases: Iterable<MatrixCase>;
    readonly total: number;
    readonly output: string;
    readonly simulated?: boolean;
    readonly parallel?: number;
    readonly capture_available?: () => boolean;
    readonly restart_capture?: () => Promise<void>;
    readonly capture: (item: MatrixCase) => Promise<CapturedReviewCase>;
    readonly review: (model: ReviewModel, item: CapturedReviewCase, activity: (message: string, backoff_ms?: number) => void) => Promise<ReviewOutcome>;
}

export const DEFAULT_PARALLEL = 12;
const MAX_CAPTURE_RESTARTS = 20;

const model_labels: Record<ReviewModel, string> = {
    "meta/muse-ember-1.1:free": "Muse Ember 1.1",
    "nvidia/nemotron-3.5-super-vl:free": "Nemotron 3.5 Super VL",
    "kilo-auto/free": "Kilo Auto",
};

/** Capture each case at the point it is needed and only reuse results for the same captured input. */
export async function run_cases(run: CaseRun): Promise<boolean> {
    const parallel = run.parallel ?? DEFAULT_PARALLEL;
    if (!Number.isSafeInteger(parallel) || parallel < 1) throw Error("Invalid model concurrency limit");
    await mkdir(run.output, { recursive: true });
    const tui = new Tui({
        title: run.simulated ? "Smoothie Control screen review · capture check" : "Smoothie Control screen review",
        plain_foreground: true,
    });
    const counts = { captured: 0, succeeded: 0, reused: 0, review_errors: 0, capture_errors: 0 };
    const models = Object.fromEntries(REVIEW_MODELS.map(model => [model, { done: 0, failures: 0, skipped: 0 }])) as
        Record<ReviewModel, { done: number; failures: number; skipped: number }>;
    const log = (level: TuiLevel, message: string) => tui.log(level, message);
    let complete = 0;
    let restarts = 0;
    let phase = "";
    let phase_start = performance.now();
    type ActiveReview = { model: ReviewModel; start: number; message: string; retry_at?: number };
    const active = new Set<ActiveReview>();
    const pending = new Set<Promise<void>>();
    const elapsed = (start: number) => format_duration(Math.floor((performance.now() - start) / 1000));
    const refresh = () => {
        tui.set_activity(`${elapsed(phase_start)} ${phase} · ${active.size}/${parallel} model slots active`);
        tui.set_counters(counts);
        for (const model of REVIEW_MODELS) {
            const { done, failures, skipped } = models[model];
            const tasks = [...active].filter(task => task.model === model);
            const task = tasks[0];
            const status = task ? "running" : done < run.total ? "waiting" : failures || skipped ? "failed" : "done";
            let message = `${failures} reviews to retry · ${skipped} capture failures`;
            if (task) {
                const seconds_left = Math.ceil(((task.retry_at ?? 0) - performance.now()) / 1000);
                const retry = task.retry_at === undefined ? "" : seconds_left > 0 ? ` in ${seconds_left}s` : " · awaiting reply";
                message = `${tasks.length} active · oldest ${elapsed(task.start)} ${task.message}${retry}`;
            }
            tui.upsert_job({ id: model, title: model_labels[model], status, done, total: run.total, message });
        }
    };
    const finish_case = () => tui.set_overall(++complete, run.total, "screen cases");
    const set_phase = (message: string) => {
        phase = message;
        phase_start = performance.now();
        refresh();
    };
    const heartbeat = tui.is_tty ? setInterval(refresh, 1000) : undefined;
    try {
        tui.set_overall(0, run.total, "screen cases");
        for (const item of run.cases) {
            if (pending.size >= parallel) {
                set_phase("Waiting for a model slot");
                await Promise.race(pending);
            }
            const { width, height } = item.viewport;
            const subject = `${item.interface} · ${item.route} · ${width}×${height}`;
            set_phase(`Checking screenshot · ${subject}`);
            log("info", `Checking screenshot · ${subject}`);
            let captured: CapturedReviewCase;
            let stored: Awaited<ReturnType<typeof store_review_case>>;
            try {
                captured = await run.capture(item);
                stored = await store_review_case(run.output, captured);
                counts.captured++;
            } catch (error) {
                counts.capture_errors++;
                for (const model of REVIEW_MODELS) {
                    models[model].done++;
                    models[model].skipped++;
                }
                await appendFile(join(run.output, "capture-failures.jsonl"), JSON.stringify({
                    type: "capture_failure", case: item, error: String(error), at: new Date().toISOString(),
                }) + "\n");
                log("error", `Capture failed · ${subject} · ${String(error)}`);
                finish_case();
                if (run.capture_available?.() === false) {
                    if (!run.restart_capture || restarts++ >= MAX_CAPTURE_RESTARTS) {
                        log("error", "Capture browser closed · stopping the sweep after saving outstanding reviews");
                        break;
                    }
                    log("warning", `Capture browser closed · restarting it (${restarts}/${MAX_CAPTURE_RESTARTS})`);
                    await run.restart_capture();
                }
                continue;
            }

            let remaining = REVIEW_MODELS.length;
            const finish_review = (model: ReviewModel) => {
                models[model].done++;
                if (--remaining === 0) finish_case();
                refresh();
            };
            for (const model of REVIEW_MODELS) {
                const label = model_labels[model];
                const filename = label.toLowerCase().replaceAll(" ", "-") + ".json";
                if (await has_saved_review(stored, filename, model)) {
                    counts.reused++;
                    log("info", `Reused ${label} · ${subject}`);
                    finish_review(model);
                    continue;
                }

                if (pending.size >= parallel) {
                    set_phase("Waiting for a model slot");
                    await Promise.race(pending);
                }
                const task: ActiveReview = {
                    model, start: performance.now(), message: `Awaiting reply · ${subject}`,
                };
                active.add(task);
                const activity = (message: string, backoff_ms?: number) => {
                    task.message = `${message} · ${subject}`;
                    task.retry_at = backoff_ms === undefined ? undefined : performance.now() + backoff_ms;
                    refresh();
                };
                const review = (async () => {
                    try {
                        log("info", `${label} · Requesting review · ${subject}`);
                        const result = await run.review(model, captured, activity);
                        activity("Saving model result");
                        const record = JSON.stringify({ ...result, model, input_digest: stored.input_digest, completed_at: new Date().toISOString() }, null, 2);
                        await atomic_write(join(stored.directory, `attempt-${crypto.randomUUID()}.json`), record);
                        await atomic_write(join(stored.directory, filename), record);
                        if (result.status === "ok") {
                            counts.succeeded++;
                            const route = result.fallback ? `${label} via Kilo Auto` : label;
                            log("success", `${route} · ${subject} · ${result.findings.problems.length} problems, ${result.findings.improvements.length} improvements`);
                        } else {
                            models[model].failures++;
                            counts.review_errors++;
                            log("warning", `${label} · ${subject} · ${result.error}`);
                        }
                    } catch (error) {
                        models[model].failures++;
                        counts.review_errors++;
                        log("error", `${label} · ${subject} · ${String(error)}`);
                    } finally {
                        active.delete(task);
                        finish_review(model);
                    }
                })().finally(() => pending.delete(review));
                pending.add(review);
                refresh();
            }
        }
        set_phase("Finishing outstanding reviews");
        await Promise.all(pending);
        tui.record("summary", { ...counts, complete, total: run.total, output: run.output, simulated: !!run.simulated });
        if (tui.is_tty) {
            const warnings = tui.get_log_rows().filter(line => / (WARNING|ERROR) /.test(line)).slice(-5);
            tui.close();
            console.log(`Smoothie Control screen review processed ${complete}/${run.total} cases.`);
            const reviews = run.simulated ? "simulated reviews" : "reviewed";
            console.log(`${counts.captured} captured, ${counts.succeeded} ${reviews}, ${counts.reused} reused, ${counts.review_errors} review errors, ${counts.capture_errors} capture errors.`);
            for (const line of warnings) console.log(line);
            console.log(`Results saved in ${run.output}`);
        }
        return complete === run.total && counts.review_errors === 0 && counts.capture_errors === 0;
    } finally {
        await Promise.allSettled(pending);
        clearInterval(heartbeat);
        tui.close();
    }
}
