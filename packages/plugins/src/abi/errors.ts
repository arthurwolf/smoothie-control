import type { Result, ScError } from '@smoothie-control/contracts';
export const ABI_STATUS = Object.freeze({ invalid: -1, small: -2, unsupported: -3, denied: -4, exhausted: -5, state: -6, identity: -7, retired: -8, unavailable: -9, internal: -10 });
/** Construct a bounded canonical failure without engine objects or addresses. */
export function failure<T>(code: string, message: string): Result<T> {
  return { ok: false, error: { code, message: bounded_message(message), retryable: false } };
}
/** Convert canonical errors to the portable synchronous import status. */
export function abi_status(error: ScError): number {
  if (/permission|denied|capability/.test(error.code)) return -4;
  if (/limit|exhaust|queue/.test(error.code)) return -5;
  if (/unsupported/.test(error.code)) return -3;
  if (/retired|disposed/.test(error.code)) return -8;
  if (/state/.test(error.code)) return -6;
  if (/identity/.test(error.code)) return -7;
  if (/unavailable/.test(error.code)) return -9;
  if (/internal/.test(error.code)) return -10;
  return -1;
}

/** Never split a scalar or forward malformed UTF-16 into the strict JSON writer. */
export function bounded_message(message:string):string{let output='',bytes=0;for(const scalar of message){const code=scalar.codePointAt(0)!;if(code>=0xd800&&code<=0xdfff)return 'Invalid Unicode diagnostic';const size=new TextEncoder().encode(scalar).length;if(bytes+size>512)break;bytes+=size;output+=scalar;}return output;}
