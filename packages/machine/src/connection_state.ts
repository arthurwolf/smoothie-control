import type { RequestKey } from '@smoothie-control/contracts';
/** Platform connection handle and internal command keys occupy different request ranges. */
export class ConnectionState {
  session_id = 0;
  request_id = 0x80000000;
  key: RequestKey | undefined;
  /** Detached correlation state for atomic dispatch. */
  copy(): ConnectionState { const next = new ConnectionState(); next.session_id = this.session_id; next.request_id = this.request_id; next.key = this.key ? {...this.key} : undefined; return next; }
  /** Called only after previous session work has terminated. No wrapping/reuse. */
  begin(): RequestKey | undefined {
    if (this.session_id === 0xffffffff) return undefined;
    this.session_id++;
    this.request_id = 0x80000000;
    this.key = {session_id:this.session_id,request_id:this.request_id++};
    return this.key;
  }
  /** Each wire command, including polls, receives its own key distinct from its parent. */
  allocate(): RequestKey | undefined {
    if (this.request_id > 0xffffffff || !this.key) return undefined;
    return {session_id:this.session_id,request_id:this.request_id++};
  }
}
