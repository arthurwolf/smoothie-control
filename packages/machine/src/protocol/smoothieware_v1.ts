import type { ProtocolProfile } from './profile_types';
import { supported_operations } from './supported_operations';
/** V1 edge dialect, explicitly selected by host; never inferred from generic ok. */
export const smoothieware_v1: ProtocolProfile = Object.freeze({ generation:'v1',command_bytes:128,operations:supported_operations,source_root:'https://github.com/Smoothieware/Smoothieware/tree/38e2cc083db0e4f768535a9bf2d32cdf104ea980/src' });
