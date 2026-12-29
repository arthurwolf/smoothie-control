// External
import type { AssetReference, JsonValue, Result, Tone } from '@smoothie-control/contracts';
// Ours
import { success, failure, boundary_error } from '../result';
import type { ContentFiles } from '../content/content_files';

interface SoundRequest {
    id: string;
    asset?: AssetReference;
    tone?: Tone;
    signal: AbortSignal;
}

interface Playback {
    controller: AbortController;
    gain?: GainNode;
}

/** No alert backlog. A request owns its slot from the file read until the
 * last native operation finishes, including a non-cancellable browser decode. */
export class AudioService {
    private context?: AudioContext;
    private readonly requests = new Map<string, Playback>();
    private muted = true;
    private volume = 0.3;
    private disposed = false;

    constructor(
        private readonly create_context: () => AudioContext,
        private readonly content_files: Pick<ContentFiles, 'read'>,
        private readonly max_bytes = 4 * 1024 * 1024,
        private readonly max_active = 8,
    ) {}

    /** A later unmute cannot bring back a request that was already cancelled. */
    configure(enabled: boolean, volume: number): void {
        this.muted = !enabled;
        this.volume = Math.min(1, Math.max(0, Number.isFinite(volume) ? volume : 0));
        for (const playback of this.requests.values()) {
            if (this.muted) playback.controller.abort();
            else if (playback.gain) playback.gain.gain.value = this.volume;
        }
    }

    /** Create the audio context only on an explicit browser gesture. */
    async unlock(): Promise<Result<void>> {
        if (this.disposed) return failure('disposed', 'Audio service closed.', false);
        try {
            const context = this.context ??= this.create_context();
            await context.resume();
            if (this.disposed) return failure('disposed', 'Audio service closed.', false);
            return context.state === 'running' ? success(undefined)
                : failure('audio_gesture_required', 'Enable sound with an explicit browser gesture.');
        } catch (error) { return { ok: false, error: boundary_error(error, 'Enable browser sound') }; }
    }

    /** Do not connect any nodes until file loading, decoding and admission finish. */
    async play(input: SoundRequest): Promise<Result<JsonValue>> {
        if (this.disposed || input.signal.aborted) return failure('cancelled', 'Sound request retired.');
        if (this.muted) return success({ muted: true });
        const context = this.context;
        if (!context || context.state !== 'running') return failure('audio_gesture_required', 'Enable sound in appearance settings before playback.');
        if (this.requests.size >= this.max_active || this.requests.has(input.id)) return failure('audio_limit', 'Too many current sound requests.');
        const controller = new AbortController();
        const playback: Playback = { controller };
        const abort = (): void => controller.abort();
        this.requests.set(input.id, playback);
        input.signal.addEventListener('abort', abort, { once: true });
        let source: AudioScheduledSourceNode | undefined;
        try {
            if (input.asset) {
                const loaded = await this.content_files.read(input.asset.interface_id, input.asset.path, this.max_bytes, controller.signal);
                if (controller.signal.aborted) return failure('cancelled', 'Sound read retired.');
                if (!loaded.ok) return loaded;
                // ContentFiles returns a private copy. The browser may detach its buffer.
                const bytes = loaded.value;
                const encoded = bytes.buffer instanceof ArrayBuffer && !bytes.byteOffset && bytes.byteLength === bytes.buffer.byteLength
                    ? bytes.buffer : new Uint8Array(bytes).buffer;
                const buffer = await context.decodeAudioData(encoded);
                if (controller.signal.aborted) return failure('cancelled', 'Sound decode retired.');
                if (buffer.duration > 30 || buffer.numberOfChannels * buffer.length > 4 * 1024 * 1024) {
                    return failure('audio_limit', 'Decoded sound exceeds host limits.', false);
                }
                const player = context.createBufferSource();
                source = player;
                player.buffer = buffer;
            } else if (input.tone) {
                const { frequency_hz, duration_ms } = input.tone;
                if (!Number.isFinite(frequency_hz) || frequency_hz < 20 || frequency_hz > 20000 ||
                    !Number.isFinite(duration_ms) || duration_ms < 1 || duration_ms > 10000) {
                    return failure('audio_limit', 'Tone parameters exceed host limits.', false);
                }
                const oscillator = context.createOscillator();
                source = oscillator;
                oscillator.frequency.value = frequency_hz;
            } else return failure('sound_missing', 'Sound request has no tone or package asset.', false);

            if (controller.signal.aborted || context.state !== 'running') return failure('cancelled', 'Sound playback retired.');
            const gain = context.createGain();
            playback.gain = gain;
            gain.gain.value = this.volume;
            gain.connect(context.destination);
            source.connect(gain);
            return await this.start({ context, source, signal: controller.signal, tone: input.tone });
        } catch (error) {
            if (controller.signal.aborted) return failure('cancelled', 'Sound playback cancelled.');
            return { ok: false, error: boundary_error(error, 'Play package sound') };
        } finally {
            input.signal.removeEventListener('abort', abort);
            this.requests.delete(input.id);
            try { source?.disconnect(); }
            finally { playback.gain?.disconnect(); }
        }
    }

    /** Settle each request once even if stop triggers an ended event. */
    private start({ context, source, signal, tone }: {
        context: AudioContext;
        source: AudioScheduledSourceNode;
        signal: AbortSignal;
        tone: Tone | undefined;
    }): Promise<Result<JsonValue>> {
        return new Promise(resolve => {
            const finish = (result: Result<JsonValue>): void => {
                signal.removeEventListener('abort', stop);
                source.onended = null;
                resolve(result);
            };
            const stop = (): void => {
                finish(failure('cancelled', 'Sound playback cancelled.'));
                try { source.stop(); } catch { /* Already stopped. */ }
            };
            if (signal.aborted) { stop(); return; }
            signal.addEventListener('abort', stop, { once: true });
            source.onended = () => finish(success(null));
            try {
                source.start();
                if (tone) source.stop(context.currentTime + tone.duration_ms / 1000);
            } catch (error) {
                finish({ ok: false, error: boundary_error(error, 'Start sound') });
            }
        });
    }

    /** Cancel a read, a decode or active playback. */
    cancel(id: string): void { this.requests.get(id)?.controller.abort(); }

    /** Stop active playback and ignore outstanding decode results. */
    async dispose(): Promise<void> {
        this.disposed = true;
        for (const playback of this.requests.values()) playback.controller.abort();
        const context = this.context;
        this.context = undefined;
        await context?.close();
    }
}
