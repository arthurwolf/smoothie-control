/** Local abort prevents an undeclared env.abort import. No host pointer is exposed. */
export function abort(message: string | null = null, file: string | null = null, line: u32 = 0, column: u32 = 0): void { unreachable(); }
