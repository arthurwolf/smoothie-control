import type { Result } from '@smoothie-control/contracts';
import { failure } from '../diagnostics';
// Every decode consumes one complete line without streaming or retaining partial input.
const LINE_TEXT = new TextDecoder('utf-8',{fatal:true,ignoreBOM:true});

/** Copied wire bytes, LF/CRLF framing, and strict UTF-8 text. Ambiguity retires the session. */
export class LineDecoder {
  private pending: number[] = [];
  private line: number[] = [];
  private carriage_return = false;
  constructor(private readonly max_receive: number, private readonly max_line: number) {}
  append(bytes: Uint8Array): Result<void> {
    if (bytes.length + this.pending.length + this.line.length + Number(this.carriage_return) > this.max_receive) return failure('receive_overflow','Receive buffer exceeded; response ownership lost');
    for (const byte of bytes) this.pending.push(byte);
    return {ok:true,value:undefined};
  }
  /** Decoder runs only at complete lines, so multibyte characters may span arbitrary callbacks. */
  drain(max_lines: number, max_bytes: number, config_eof = false): Result<string[]> {
    const lines: string[] = []; let consumed = 0;
    while (consumed < this.pending.length && consumed < max_bytes && lines.length < max_lines) {
      const byte = this.pending[consumed++];
      if (this.carriage_return && byte !== 10) return failure('malformed_response','Bare CR inside protocol text');
      if (byte === 26 && config_eof) {
        try { if (this.line.length) lines.push(LINE_TEXT.decode(new Uint8Array(this.line))); }
        catch { return failure('malformed_response','Invalid UTF-8 configuration text'); }
        this.line = [];
        if (lines.length >= max_lines) { consumed--; break; }
        lines.push('\x1a'); continue;
      }
      if (byte === 13) { this.carriage_return = true; continue; }
      if (byte === 10) {
        this.carriage_return = false;
        try { lines.push(LINE_TEXT.decode(new Uint8Array(this.line))); }
        catch { return failure('malformed_response','Invalid UTF-8 protocol text'); }
        this.line = []; continue;
      }
      if (byte === undefined || byte < 32 && byte !== 9 || byte === 127) return failure('malformed_response','Protocol control byte rejected');
      if (this.line.length >= this.max_line) return failure('line_too_long','Protocol line exceeds byte bound; response ownership lost');
      this.line.push(byte);
    }
    this.pending.splice(0,consumed); return {ok:true,value:lines};
  }
  copy(): LineDecoder { const next = new LineDecoder(this.max_receive,this.max_line); next.pending = [...this.pending]; next.line = [...this.line]; next.carriage_return = this.carriage_return; return next; }
  buffered(): boolean { return this.pending.length > 0 || this.line.length > 0 || this.carriage_return; }
  clear(): void { this.pending = []; this.line = []; this.carriage_return = false; }
}
