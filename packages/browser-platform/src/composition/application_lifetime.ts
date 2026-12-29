/** Roll back partially initialized services in the opposite order of acquisition. */
export class ConstructionScope {
    private readonly actions: Array<() => void | Promise<unknown>> = [];

    push(action: () => void | Promise<unknown>): void { this.actions.push(action); }

    rollback(): void {
        for (const action of this.actions.splice(0).reverse()) {
            try { void Promise.resolve(action()).catch(() => undefined); }
            catch { /* Continue retiring the other services. Preserve the construction error. */ }
        }
    }

    /** The fully initialized application's ordered shutdown takes ownership. */
    commit(): void { this.actions.length = 0; }
}

/** A theme read can outlive an interface or be superseded by another preference. */
export class ThemeRead {
    private active?: AbortController;

    begin(): AbortSignal {
        this.cancel();
        this.active = new AbortController();
        return this.active.signal;
    }

    cancel(): void {
        const previous = this.active;
        this.active = undefined;
        previous?.abort();
    }
}
