import { chromium } from 'playwright-core';
import { resolve, sep } from 'node:path';

if (!process.env.NI_BUILD_REMOTE_JOB) throw Error('Use isolated ni-build qualification.');
const root = resolve('web/dist');
const server = Bun.serve({ hostname: '127.0.0.1', port: 0, async fetch(request) {
    const pathname = new URL(request.url).pathname;
    const path = resolve(root, '.' + (pathname === '/' ? '/index.html' : pathname));
    if (!path.startsWith(root + sep)) return new Response('Forbidden', { status: 403 });
    const file = Bun.file(path);
    return await file.exists() ? new Response(file) : new Response('Missing', { status: 404 });
}});
const browser = await chromium.launch({ executablePath: '/snap/bin/chromium', headless: true, args: ['--disable-dev-shm-usage'] });
try {
    const context = await browser.newContext({ viewport: { width: 1050, height: 840 } });
    let page = await context.newPage();
    const errors: string[] = [];
    const primary = 'https://screen-ai-primary.invalid/edit';
    const alternate = 'https://screen-ai-alternate.invalid/edit';
    const sent: string[] = [];
    const viewports: Array<{ width: number; height: number; shape: string }> = [];
    let calls = 0;
    const scoped_requests: Array<{scope: string; axis: string}> = [];
    const configure_page = async () => {
        page.setDefaultTimeout(10000);
        page.on('pageerror', error => errors.push(error.message));
        await page.route('**/*', async route => {
            const request = route.request();
            const url = request.url();
            if (new URL(url).origin === server.url.origin) return route.continue();
            if (url !== primary && url !== alternate) return route.abort();
            const headers = { 'access-control-allow-origin': server.url.origin, 'access-control-allow-methods': 'POST',
                'access-control-allow-headers': 'content-type' };
            if (request.method() === 'OPTIONS') return route.fulfill({ status: 204, headers });
            sent.push(url);
            const body = request.postDataJSON() as {
                request_id: string; source: string; instruction: string;
                scope: string; parameters: { axis: string };
                viewport: { width: number; height: number; shape: string };
            };
            viewports.push(body.viewport);
            if (body.source.includes('id: synthetic-max-speed')) {
                scoped_requests.push({ scope: body.scope, axis: body.parameters.axis });
                const binding = body.scope === 'current_version' ? 'machine.axes.z.value'
                    : "parameters.axis == 'X' ? machine.axes.x.value : parameters.axis == 'Y' ? machine.axes.y.value : machine.axes.z.value";
                const yaml = body.source + `    - id: axis-position
      kind: value
      bindings:
        value: "${binding}"
      layout: {position: absolute, top: 8, right: 8, width: 96, height: 36}
`;
                return route.fulfill({ headers, json: { version: 1, request_id: body.request_id, yaml } });
            }
            if (url === primary) return route.fulfill({ status: 503, headers });
            if (body.instruction === 'Keep the source unchanged.')
                return route.fulfill({ headers, json: { version: 1, request_id: body.request_id, yaml: body.source } });
            if (body.instruction === 'Generate a preview to discard.') {
                const yaml = body.source.replaceAll('Printer status', 'Discardable printer preview');
                return route.fulfill({ headers, json: { version: 1, request_id: body.request_id, yaml } });
            }
            calls++;
            const label = calls === 1 ? 'AI printer preview' : 'Refined printer preview';
            const yaml = calls === 3 ? 'root: [invalid' :
                body.source.replaceAll(calls === 1 ? 'Printer status' : 'AI printer preview', label);
            return route.fulfill({ headers, json: { version: 1, request_id: body.request_id, yaml } });
        });
    };
    await configure_page();
    await page.goto(server.url.href);
    await page.getByRole('button', { name: 'Printer demo', exact: true }).click();
    let scene = page.locator('.runtime-scene').first();
    await scene.getByText('Printer status', { exact: true }).waitFor();
    const editor_row = scene.getByText('Edit screen with AI…', { exact: true });
    let dialog = page.getByRole('dialog', { name: 'Edit screen with AI' });
    const box = await scene.boundingBox();
    if (!box) throw Error('Missing touch surface');
    const point = {x: box.x + box.width / 2, y: box.y + box.height / 2};
    await scene.evaluate((surface, {x, y}) => surface.dispatchEvent(new PointerEvent('pointerdown', {
        pointerId: 42, pointerType: 'touch', clientX: x, clientY: y, bubbles: true, cancelable: true,
    })), point);
    await editor_row.waitFor();
    await scene.evaluate((surface, {x, y}) => surface.dispatchEvent(new PointerEvent('pointerup', {
        pointerId: 42, pointerType: 'touch', clientX: x, clientY: y, bubbles: true, cancelable: true,
    })), point);
    await editor_row.click();
    await dialog.getByRole('textbox').waitFor();
    await dialog.getByRole('button', {name: 'Close editor'}).click();
    await dialog.waitFor({state: 'hidden'});

    const setup = page.getByRole('button', {name: 'Setup', exact: true});
    if (await setup.getAttribute('aria-expanded') !== 'true') await setup.click();
    const preferences = page.getByRole('region', {name: 'Special presses'});
    const controls = page.getByRole('complementary', {name: 'Simulated panel controls'});
    await controls.getByRole('button', {name: '2 buttons', exact: true}).click();
    const next_gestures = preferences.locator('details').filter({has: page.locator('summary').filter({hasText: 'Next'})}).first();
    const next_double = preferences.getByLabel('Next double press', {exact: true});
    if (!await next_double.isVisible()) await next_gestures.locator('summary').click();
    const previous_binding = await next_double.inputValue();
    await next_double.selectOption('screen_context_menu');
    await preferences.getByText('Button preferences save automatically', {exact: true}).waitFor();
    const display = page.getByLabel('Display size', {exact: true});
    const previous_display = await display.inputValue();
    await display.selectOption('144p');
    await controls.locator('.key-next').click({clickCount: 2});
    const menu = scene.getByRole('listbox');
    await menu.waitFor();
    const editor_option = menu.locator('[data-item-key="ai_edit"]');
    const focused_editor = scene.locator('[role="listbox"][data-focused="true"] [data-item-key="ai_edit"][aria-selected="true"]');
    for (let step = 0; step < 6 && await focused_editor.count() === 0; step++) {
        const previous = await scene.evaluate(surface => {
            const focused = surface.querySelector('[data-focused="true"]');
            return focused?.getAttribute('aria-activedescendant') ?? focused?.getAttribute('data-node-id') ?? null;
        });
        await controls.locator('.key-next').click();
        await page.waitForFunction(previous => {
            const focused = document.querySelector('.runtime-scene [data-focused="true"]');
            const current = focused?.getAttribute('aria-activedescendant') ?? focused?.getAttribute('data-node-id') ?? null;
            return current !== previous;
        }, previous);
    }
    await focused_editor.waitFor();
    const item = await editor_option.boundingBox();
    const list = await menu.boundingBox();
    if (!item || !list || item.y < list.y || item.y + item.height > list.y + list.height)
        throw Error('Next selected the editor row without bringing it into view.');
    await controls.locator('.key-click').click();
    await dialog.getByRole('textbox').waitFor();
    await dialog.getByRole('button', {name: 'Close editor'}).click();
    await dialog.waitFor({state: 'hidden'});
    await next_double.selectOption(previous_binding);
    await preferences.getByText('Button preferences save automatically', {exact: true}).waitFor();
    await display.selectOption(previous_display);
    console.log('Mounted editor opened through touch hold and through an assigned gesture followed by Next and Enter on the compact panel.');
    await scene.getByText('Printer status', { exact: true }).click({ button: 'right' });
    await editor_row.click();
    await dialog.getByRole('textbox').fill('Keep the source unchanged.');
    await dialog.getByLabel('I approve sharing', { exact: false }).check();
    await dialog.getByLabel('Allow fallback', { exact: false }).check();
    await dialog.getByRole('button', { name: 'Generate preview' }).click();
    let preview = dialog.locator('.review-stage');
    await dialog.getByText('The preview contains no changes to save.').waitFor();
    if (await dialog.getByRole('button', { name: 'Apply changes' }).isEnabled())
        throw Error('An unchanged candidate can be applied.');
    await dialog.getByRole('textbox').fill('Change the heading.\nKeep the existing actions.');
    await dialog.getByRole('button', { name: 'Refine', exact: true }).click();
    await preview.getByText('AI printer preview', { exact: true }).waitFor();
    await scene.getByText('Printer status', { exact: true }).waitFor();
    await dialog.getByRole('button', { name: 'Original', exact: true }).click();
    await preview.getByText('Printer status', { exact: true }).waitFor();
    await dialog.getByRole('textbox').fill('Use a refined heading.');
    await dialog.getByRole('button', { name: 'Refine', exact: true }).click();
    await preview.getByText('Refined printer preview', { exact: true }).waitFor();
    await dialog.getByRole('button', { name: 'Try again', exact: true }).click();
    await dialog.getByRole('alert').waitFor();
    await preview.getByText('Refined printer preview', { exact: true }).waitFor();
    await scene.getByText('Printer status', { exact: true }).waitFor();
    await page.setViewportSize({ width: 390, height: 720 });
    await page.waitForFunction(() => {
        const editor = document.querySelector<HTMLDialogElement>('.ai-editor');
        if (!editor?.open) return false;
        const bounds = editor.getBoundingClientRect();
        return bounds.left >= 0 && bounds.right <= window.innerWidth;
    });
    await dialog.getByText('YAML changes', {exact: true}).click();
    await dialog.locator('code .removed').filter({hasText: 'Printer status'}).first().waitFor();
    await dialog.locator('code .added').filter({hasText: 'Refined printer preview'}).first().waitFor();
    const body_overflows = await dialog.locator('.editor-body').evaluate(body => body.scrollWidth > body.clientWidth);
    if (body_overflows) throw Error('Long YAML lines widened the screen editor beyond its viewport.');
    await dialog.getByRole('button', { name: 'Apply changes' }).click();
    await page.setViewportSize({ width: 1050, height: 840 });
    await dialog.getByText('Screen edit saved.').waitFor();
    await scene.getByText('Refined printer preview', { exact: true }).waitFor();
    await dialog.getByRole('button', { name: 'Undo screen edit' }).click();
    await dialog.waitFor({ state: 'hidden' });
    await scene.getByText('Printer status', { exact: true }).waitFor();
    const prepare = scene.getByRole('button', { name: 'Prepare', exact: true });
    await prepare.focus();
    await scene.getByText('Printer status', { exact: true }).click({ button: 'right' });
    await editor_row.click();
    await dialog.getByRole('textbox').fill('Generate a preview to discard.');
    await dialog.getByLabel('I approve sharing', { exact: false }).check();
    await dialog.getByLabel('Allow fallback', { exact: false }).check();
    await dialog.getByRole('button', { name: 'Generate preview' }).click();
    const discardable = preview.getByText('Discardable printer preview', { exact: true });
    const generation_error = dialog.getByRole('alert');
    await discardable.or(generation_error).first().waitFor();
    if (await generation_error.isVisible())
        throw Error(`Discard preview was rejected: ${await generation_error.innerText()}`);
    await page.setViewportSize({ width: 390, height: 720 });
    await page.waitForFunction(() => {
        const surface = document.querySelector('.review-stage .runtime-scene');
        const root = surface?.querySelector('[data-node-id="n1"]');
        if (!surface?.hasAttribute('inert') || !root) return false;
        const scene = surface.getBoundingClientRect();
        const content = root.getBoundingClientRect();
        return content.width >= scene.width - 1 && content.height >= scene.height - 1;
    });
    await dialog.getByRole('button', { name: 'Discard', exact: true }).click();
    await dialog.waitFor({ state: 'hidden' });
    if (!await prepare.evaluate(button => button === document.activeElement))
        throw Error('Discard did not restore browser focus to the originating panel control.');
    await page.setViewportSize({ width: 1050, height: 840 });
    await scene.getByText('Printer status', { exact: true }).waitFor();
    if (sent.join(',') !== [primary, alternate, primary, alternate, primary, alternate, primary, alternate, primary, alternate].join(',') || errors.length)
        throw Error(JSON.stringify({ sent, errors }));
    if (viewports.some(viewport => !viewport || viewport.width < 1 || viewport.height < 1 ||
        !['rect', 'round'].includes(viewport.shape))) throw Error('Generation did not send valid display geometry.');
    console.log('Mounted editor passed multiline entry, fallback, review, refinement, failed-retry recovery, narrow review, Apply, Undo and Discard.');

    await page.setViewportSize({ width: 390, height: 720 });
    await display.selectOption('esp-round');
    await scene.getByText('Printer status', { exact: true }).click({ button: 'right' });
    await editor_row.click();
    await dialog.getByRole('textbox').fill('Generate a preview to discard.');
    await dialog.getByLabel('I approve sharing', { exact: false }).check();
    await dialog.getByLabel('Allow fallback', { exact: false }).check();
    await dialog.getByRole('button', { name: 'Generate preview' }).click();
    await discardable.or(generation_error).first().waitFor();
    if (await generation_error.isVisible())
        throw Error(`Round preview was rejected: ${await generation_error.innerText()}`);
    if (viewports.at(-1)?.shape !== 'round') throw Error('Round preview request did not capture the round panel.');
    await dialog.getByRole('button', { name: 'Discard', exact: true }).click();
    await dialog.waitFor({ state: 'hidden' });
    await scene.getByText('Printer status', { exact: true }).waitFor();
    await page.setViewportSize({ width: 1050, height: 840 });
    await display.selectOption(previous_display);
    console.log('Mounted editor generated and discarded a round-panel preview at 390 px.');
    // Synthetic authored package. The three buttons open the same screen with distinct arguments.
    const screen = (id: string, children: string, parameters = '') =>
        `schema_version: "0.1"
id: ${id}
${parameters}root:
  id: root
  kind: container
  layout: {direction: column, width: {percent: 100}, height: {percent: 100}}
  children:
${children}`;
    const axis_buttons = ['X', 'Y', 'Z'].map(axis =>
        `    - id: open-${axis.toLowerCase()}
      kind: button
      text: Open ${axis}
      layout: {height: 36}
      events: {activate: [{kind: navigate, target: max-speed.yaml, mode: replace, arguments: {axis: ${axis}}}]}
`).join('');
    const files = [
        { name: 'home.yaml', source: screen('synthetic-axis-home', axis_buttons) },
        { name: 'shared/gestures-v1/screen-context.yaml',
            source: await Bun.file('examples/shared-screens/gestures-v1/screen-context.yaml').text() },
        { name: 'max-speed.yaml', source: screen('synthetic-max-speed', `    - id: heading
      kind: text
      text: Maximum speed
      layout: {height: 36}
    - id: selected-axis
      kind: text
      bindings: {text: parameters.axis}
      layout: {height: 36}
    - id: speed-limit
      kind: number_input
      value: 150
      min: 1
      max: 300
      step: 1
      a11y: {label: Maximum feedrate in millimetres per second}
      layout: {height: 42}
${axis_buttons}`, 'parameters:\n  axis: {values: [X, Y, Z], default: Z}\n') },
    ];
    let manifest = 'schema_version: "0.1"\npackage_id: synthetic-screen-ai\npackage_version: "1.0.0"\nentry_screen: home.yaml\nfiles:\n';
    for (const file of files) {
        const bytes = new TextEncoder().encode(file.source);
        const hash = Buffer.from(await crypto.subtle.digest('SHA-256', bytes)).toString('hex');
        manifest += `  - {path: ${file.name}, byte_length: ${bytes.length}, sha256: "${hash}", media_type: application/yaml}\n`;
    }
    const upload = page.getByLabel('Individual package files');
    if (!await upload.isVisible()) await page.getByRole('button', { name: 'Setup', exact: true }).click();
    await upload.evaluate((input, documents) => {
        const transfer = new DataTransfer();
        for (const document of documents)
            transfer.items.add(new File([document.source], document.name, { type: 'application/yaml' }));
        const picker = input as HTMLInputElement;
        picker.files = transfer.files;
        picker.dispatchEvent(new Event('change', { bubbles: true }));
    }, [{ name: 'package.yaml', source: manifest }, ...files]);
    const open_axis = async (axis: string) => {
        await scene.getByText('Open ' + axis, { exact: true }).click();
        await scene.locator('[data-node-id="selected-axis"]').getByText(axis, { exact: true }).waitFor();
    };
    const open_editor = async () => {
        await scene.getByText('Maximum speed', { exact: true }).click({ button: 'right' });
        await scene.getByText('Edit screen with AI…', { exact: true }).click();
        await dialog.getByLabel('Apply to').waitFor();
    };
    const generate = async (scope: string) => {
        if (await dialog.getByLabel('Apply to').inputValue() !== 'current_version')
            throw Error('The editor did not default to the current version.');
        await dialog.getByLabel('Apply to').selectOption(scope);
        if (scope === 'all_versions')
            await dialog.getByText('Affected saved overrides (1)', { exact: false }).waitFor();
        await dialog.getByRole('textbox').fill('Show a read-only axis position.');
        await dialog.getByLabel('I approve sharing', { exact: false }).check();
        await dialog.getByRole('button', { name: 'Generate preview' }).click();
        const position = preview.locator('[data-node-id="axis-position"]');
        await position.waitFor({ state: 'attached' });
        const bounds = await position.boundingBox();
        const panel = await preview.locator('.runtime-scene').boundingBox();
        if (!bounds || !panel || bounds.x < panel.x + panel.width / 2 || bounds.y >= panel.y + panel.height / 3)
            throw Error('The position readout is missing from the top-right of the preview.');
        await preview.locator('[data-node-id="speed-limit"]').waitFor({ state: 'attached' });
        if (scope === 'all_versions') {
            await dialog.getByLabel('Preview axis').selectOption('X');
            await preview.locator('[data-node-id="selected-axis"]').getByText('X', {exact: true}).waitFor();
            await scene.locator('[data-node-id="selected-axis"]').getByText('Z', {exact: true}).waitFor();
            await dialog.getByRole('button', { name: 'Original', exact: true }).click();
            await preview.locator('[data-node-id="selected-axis"]').getByText('X', {exact: true}).waitFor();
            await preview.locator('[data-node-id="axis-position"]').waitFor({ state: 'detached' });
            await scene.locator('[data-node-id="axis-position"]').waitFor({ state: 'attached' });
            await dialog.getByRole('button', { name: 'Preview', exact: true }).click();
            await preview.locator('[data-node-id="axis-position"]').waitFor({ state: 'attached' });
        } else if (await scene.locator('[data-node-id="axis-position"]').count()) {
            throw Error('Generated readout appeared in live content before Apply.');
        }
        await dialog.getByRole('button', { name: 'Apply changes' }).click();
        await dialog.getByText('Screen edit saved.').waitFor();
        await scene.locator('[data-node-id="axis-position"]').waitFor({ state: 'attached' });
    };
    await open_axis('Z');
    await open_editor();
    await generate('current_version');
    await dialog.getByRole('button', { name: 'Undo screen edit' }).click();
    await dialog.waitFor({ state: 'hidden' });
    await scene.locator('[data-node-id="axis-position"]').waitFor({ state: 'detached' });
    await open_editor();
    await generate('current_version');
    await dialog.getByRole('button', { name: 'Close editor' }).click();
    await page.close();
    page = await context.newPage();
    await configure_page();
    await page.goto(server.url.href);
    await page.getByRole('button', { name: 'Setup', exact: true }).click();
    await page.getByRole('button', { name: 'Select stored interface', exact: true }).click();
    scene = page.locator('.runtime-scene').first();
    dialog = page.getByRole('dialog', { name: 'Edit screen with AI' });
    preview = dialog.locator('.review-stage');
    for (const axis of ['X', 'Y']) {
        await open_axis(axis);
        await scene.locator('[data-node-id="axis-position"]').waitFor({ state: 'detached' });
    }
    await open_axis('Z');
    await scene.locator('[data-node-id="axis-position"]').waitFor({ state: 'attached' });
    await open_editor();
    await generate('all_versions');
    await dialog.getByRole('button', { name: 'Undo screen edit' }).click();
    await dialog.waitFor({ state: 'hidden' });
    await scene.locator('[data-node-id="axis-position"]').waitFor({ state: 'attached' });
    for (const axis of ['X', 'Y']) {
        await open_axis(axis);
        await scene.locator('[data-node-id="axis-position"]').waitFor({ state: 'detached' });
    }
    await open_axis('Z');
    await scene.locator('[data-node-id="axis-position"]').waitFor({ state: 'attached' });
    await open_editor();
    if (await dialog.getByText('This version has a stale saved edit.', { exact: false }).count())
        throw Error('Undo of the shared edit did not restore the saved Z override.');
    await generate('all_versions');
    await dialog.getByRole('button', { name: 'Close editor' }).click();
    for (const axis of ['X', 'Y', 'Z']) {
        await open_axis(axis);
        await scene.locator('[data-node-id="axis-position"]').waitFor({ state: 'attached' });
    }
    await open_editor();
    await dialog.getByText('This version has a stale saved edit.', { exact: false }).waitFor();
    if (JSON.stringify(scoped_requests) !== JSON.stringify([
        { scope: 'current_version', axis: 'Z' }, { scope: 'current_version', axis: 'Z' },
        { scope: 'all_versions', axis: 'Z' }, { scope: 'all_versions', axis: 'Z' },
    ]) || errors.length) throw Error(JSON.stringify({ scoped_requests, errors }));
    console.log('Mounted editor passed both edit scopes, scoped Undo, shared Undo restoring a Z override, fresh-tab persistence and stale override disclosure.');

} finally {
    await browser.close();
    server.stop(true);
}
