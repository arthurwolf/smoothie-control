// External
import { expect, test } from 'bun:test';
import type { Result } from '@smoothie-control/contracts';
import type { ScreenAiEditTarget } from '@smoothie-control/core';
// Ours
import { ScreenAiEditController } from '../content/screen_ai_edit_controller';
import { failure, success } from '../result';
import { Driver, frame, required, screen } from '../../../core/src/test/runtime_helpers';

const encode = (value: string) => new TextEncoder().encode(value);
const target: ScreenAiEditTarget = {
    kind: 'open_screen_ai_editor', session_id: 1, screen_instance_id: 2,
    interface_id: 'browser:fixture', path: 'home.yaml', parameters: { axis: 'Z' },
    content_sha256: new Bun.CryptoHasher('sha256').update('original').digest('hex'),
};

test('an unchanged preview remains reviewable without publishing or creating undo history', async () => {
    const visible_frame = frame(new Driver().load(screen('home')));
    let writes = 0;
    const controller = required(ScreenAiEditController.open(target, encode('original'), {
        is_current: () => true,
        generate: async () => success(encode('original')),
        preview: async () => success({ frame: visible_frame, dependencies: [] }),
        publish: async () => { writes++; return success('saved'); },
    }));
    try {
        expect(await controller.generate('Check the existing layout.')).toEqual(success(visible_frame));
        expect(controller.has_changes()).toBe(false);
        expect(await controller.apply()).toMatchObject({ ok: false, error: { code: 'edit_unchanged' } });
        expect(writes).toBe(0);
    } finally {
        controller.close();
    }
});

test('publishes only the last admitted preview and keeps it after save and retry failures', async () => {
    const visible_frame = frame(new Driver().load(screen('home')));
    let generation = 0;
    let writes = 0;
    let finish!: (result: Result<string>) => void;
    const dependency = encode('captured theme');
    const controller = required(ScreenAiEditController.open(target, encode('original'), {
        is_current: () => true,
        generate: async () => success(encode(++generation === 1 ? 'approved' : 'unadmitted')),
        preview: async () => generation === 1
            ? success({ frame: visible_frame, dependencies: [{ path: 'theme.yaml', bytes: dependency }] })
            : failure('invalid_candidate', 'Rejected'),
        publish: async (origin, edit) => {
            writes++;
            expect(origin).toEqual(target);
            expect(edit).toEqual({
                original: encode('original'), candidate: encode('approved'), scope: 'current_version',
                dependencies: [{ path: 'theme.yaml', bytes: encode('captured theme') }],
            });
            return new Promise(resolve => { finish = resolve; });
        },
    }));
    try {
        expect(await controller.apply()).toMatchObject({ ok: false, error: { code: 'edit_preview_required' } });
        expect((await controller.generate('Show Z position.')).ok).toBe(true);
        dependency.fill(0);
        expect((await controller.retry()).ok).toBe(false);
        expect(writes).toBe(0);
        const first = controller.apply();
        expect(await controller.apply()).toMatchObject({ ok: false, error: { code: 'edit_busy' } });
        finish(failure('edit_conflict', 'Source changed'));
        expect((await first).ok).toBe(false);
        const second = controller.apply();
        finish(success('saved'));
        expect(await second).toEqual(success('saved'));
        expect(await controller.apply()).toMatchObject({ ok: false, error: { code: 'edit_stale' } });
        expect(writes).toBe(2);
    } finally {
        controller.close();
    }
});

test('all versions uses the base when the displayed version already has an override', async () => {
    const base = encode('everyone');
    const effective = encode('original');
    const updated = encode('all axes');
    const visible_frame = frame(new Driver().load(screen('home')));
    const controller = required(ScreenAiEditController.open_captured(target, {
        base, effective, base_sha256: new Bun.CryptoHasher('sha256').update(base).digest('hex'), stale_override: false, saved_override_count: 0,
        publish: async edit => {
            expect(edit.scope).toBe('all_versions');
            expect(edit.original).toEqual(base);
            expect(edit.candidate).toEqual(updated);
            return success('saved');
        },
        undo: async () => success(undefined),
    }, {
        is_current: origin => origin.content_sha256 === target.content_sha256,
        generate: async (origin, attempt) => {
            expect(origin).toEqual(target);
            expect(attempt.input).toEqual(base);
            return success(updated);
        },
        preview: async original => {
            expect(original).toEqual(base);
            return success({ frame: visible_frame, dependencies: [] });
        },
    }));
    try {
        required(controller.select_scope('all_versions'));
        required(controller.select_scope('current_version'));
        required(controller.select_scope('all_versions'));
        required(await controller.generate('Change all axes.'));
        expect(controller.select_scope('current_version').ok).toBe(false);
        expect(await controller.apply()).toEqual(success('saved'));
    } finally {
        controller.close();
    }
});
