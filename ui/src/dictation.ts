async function transcribe(chunks: Blob[]): Promise<string> {
    const response = await fetch('./api/transcribe', {
        method: 'POST', body: new Blob(chunks, { type: 'audio/webm' }),
    });
    const result = await response.json() as { text?: string; error?: string };
    if (!response.ok) throw new Error(result.error ?? 'Transcription failed.');
    return result.text?.trim() ?? '';
}

export async function startDictation(callbacks: {
    update: (text: string) => void;
    stopping: () => void;
    finish: (result: string | Error) => void;
}): Promise<() => void> {
    const stream = await navigator.mediaDevices.getUserMedia({ audio: true });
    const chunks: Blob[] = [];
    let timer: ReturnType<typeof setTimeout>;
    let preview: Promise<void> | undefined;
    try {
        const recorder = new MediaRecorder(stream, { mimeType: 'audio/webm;codecs=opus', audioBitsPerSecond: 64000 });
        const stop = () => {
            if (recorder.state === 'recording') {
                callbacks.stopping();
                recorder.stop();
            }
        };
        recorder.ondataavailable = event => {
            if (event.data.size) chunks.push(event.data);
            if (!event.data.size || recorder.state !== 'recording' || preview) return;
            // Each request includes the initial WebM header and is serialized with the final transcript.
            preview = transcribe(chunks).then(text => {
                if (text) callbacks.update(text);
            }).catch(() => undefined).finally(() => { preview = undefined; });
        };
        recorder.onstop = async () => {
            clearTimeout(timer);
            for (const track of stream.getTracks()) track.stop();
            await preview;
            try {
                callbacks.finish(await transcribe(chunks));
            } catch (error) {
                callbacks.finish(error instanceof Error ? error : new Error(String(error)));
            }
        };
        recorder.start(2500);
        timer = setTimeout(stop, 60000);
        return stop;
    } catch (error) {
        for (const track of stream.getTracks()) track.stop();
        throw error;
    }
}
