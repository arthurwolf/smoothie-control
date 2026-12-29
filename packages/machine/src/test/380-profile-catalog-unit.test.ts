import {expect, it} from 'bun:test';
import {smoothieware_v1} from '../protocol/smoothieware_v1';
import {smoothieware_v2} from '../protocol/smoothieware_v2';

it('should expose V2-specific commands only on the generation that implements them', () => {
    for (const kind of ['job_move','job_delete','probe_search','work_systems','installation_identity']) {
        expect(smoothieware_v1.operations.some(op => op.kind === kind)).toBe(false);
        expect(smoothieware_v2.operations.filter(op => op.kind === kind)).toHaveLength(1);
    }
    for (const profile of [smoothieware_v1, smoothieware_v2]) {
        expect(profile.command_bytes).toBe(128);
        expect(profile.operations.find(op => op.kind === 'stop')?.mutating).toBe(true);
    }
});
