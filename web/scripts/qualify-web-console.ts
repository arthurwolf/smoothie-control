/** Exercise the embedded console itself. All network traffic ends at a synthetic card in this process. */
// External
import { chromium, type Page, type Route } from 'playwright-core';
import { strict as assert } from 'node:assert';

interface ConsolePage extends Window {
    getFile(path: string, progress?: (fraction: number) => void, token?: number, asBlob?: boolean): Promise<Uint8Array | Blob>;
    putFile(path: string, data: Blob | Uint8Array, progress?: (fraction: number) => void): Promise<void>;
    listDir(path: string): Promise<unknown[]>;
    api(command: string): Promise<string>;
}

const origin = 'http://console.invalid';
const path = '/fixture.bin';
const fixture = Buffer.alloc(131_077);
for (let index = 0; index < fixture.length; index++) fixture[index] = (index * 17 + 3) & 255;

/** Independent bit-at-a-time CRC for the upload guard and the close reply. */
function checksum(bytes: Uint8Array): number {
    let crc = 0xffffffff;
    for (const byte of bytes) {
        crc ^= byte;
        for (let bit = 0; bit < 8; ++bit) crc = (crc >>> 1) ^ ((crc & 1) ? 0xedb88320 : 0);
    }
    return (crc ^ 0xffffffff) >>> 0;
}

/** Record protocol ordering and validate every byte before marking an upload complete. */
class Card {
    readonly commands: string[] = [];
    readonly ranges: string[] = [];
    private readonly writes: Buffer[] = [];
    private offset = 0;
    private expected = 0;
    private digest = 0;
    private writing = false;
    private closed = false;
    mode: 'regular' | 'stale' | 'wrong-range' | 'bad-crc' | 'crc-change' = 'regular';

    /** Reply only to storage commands used by this isolated page. */
    command(line: string): string {
        const words = line.replace(/ --machine$/, '').split(' ');
        const op = words[0] === 'fs' ? words[1] : words[0];
        assert.ok(op);
        this.commands.push(op);
        if (this.writing) assert.ok(op === 'put' || op === 'close', 'interleaved write');
        switch (op) {
            case 'network': return 'OK {"state":"connected"}';
            case 'info': return 'OK firmware=fixture uptime_us=1000000 int8_free=4096';
            case 'settime': case 'hello': return 'OK';
            case 'df': return 'OK total=100 free=20';
            case 'ls':
                if (words[2] === '/broken') return 'OK total=2 next=0 ';
                if (words[2] === '/docs') return 'OK total=2 note.txt:f:10:1;another.txt:f:20:2;';
                assert.equal(words[2], '/');
                if (words[3] === '0') return 'OK total=3 next=2 docs:d:0:1;file10.txt:f:100:2;';
                assert.equal(words[3], '2');
                return 'OK total=3 file2.txt:f:10:3;';
            case 'stat':
                assert.equal(words[2], path);
                return 'OK f ' + fixture.length + ' 11';
            case 'put': {
                assert.equal(words[2], path);
                if (!this.writing) {
                    const guard = /^@(\d+):(\d+)$/.exec(words[4] ?? '');
                    assert.ok(guard);
                    this.expected = Number(guard[1]);
                    this.digest = Number(guard[2]);
                    this.writes.length = 0;
                    this.offset = 0;
                    this.closed = false;
                    this.writing = true;
                }
                assert.equal(Number(words[3]), this.offset);
                const encoded = words.at(-1)!;
                const bytes = encoded === '-' ? Buffer.alloc(0) : Buffer.from(encoded, 'base64');
                assert.ok(bytes.length <= 1536);
                this.writes.push(bytes);
                this.offset += bytes.length;
                return 'OK ' + this.offset;
            }
            case 'close': {
                assert.ok(this.writing);
                const upload = Buffer.concat(this.writes);
                assert.equal(upload.length, this.expected);
                assert.equal(checksum(upload), this.digest);
                assert.ok(upload.equals(fixture.subarray(0, this.expected)));
                this.closed = true;
                this.writing = false;
                return 'OK';
            }
            case 'crc': {
                assert.ok(this.closed);
                assert.equal(words[2], path);
                const start = Number(words[3]);
                assert.ok(Number.isSafeInteger(start) && start >= 0 && start <= this.expected);
                assert.equal(Number(words[4]), checksum(fixture.subarray(0, start)));
                const next = Math.min(this.expected, start + 65536);
                const actual = checksum(fixture.subarray(0, next));
                const stamp = this.mode === 'crc-change' && start ? '3-12' : '2-11';
                return 'OK crc=' + (this.mode === 'bad-crc' ? 'ffffffff' : actual.toString(16).padStart(8, '0')) +
                    ' size=' + this.expected + ' next=' + next + ' stamp=' + stamp;
            }
            default: throw new Error('Unexpected console operation ' + op);
        }
    }

    /** Serve only the requested range. Two fault modes emulate stale and mislabelled responses. */
    async range(route: Route): Promise<void> {
        const request = route.request();
        assert.equal(new URL(request.url()).searchParams.get('p'), path);
        const range = request.headers().range ?? '';
        const match = /^bytes=(\d+)-(\d+)$/.exec(range);
        assert.ok(match);
        const first = Number(match[1]), last = Number(match[2]);
        assert.ok(last >= first && last < fixture.length && last - first < 65536);
        this.ranges.push(range);
        const body = fixture.subarray(first, last + 1);
        const begin = this.mode === 'wrong-range' ? first + 1 : first;
        await route.fulfill({ status: 206, body, headers: {
            'Content-Range': 'bytes ' + begin + '-' + last + '/' + fixture.length,
            'Content-Length': String(body.length),
            'X-SC-Stamp': this.mode === 'stale' && first > 0 ? '3-12' : '2-11',
        } });
    }
}

/** Keyboard travel, filtering and local sorting must retain the loaded tree. */
async function tree(page: Page, card: Card): Promise<void> {
    await page.locator('#tree .tr').first().waitFor();
    await page.locator('#tree').focus();
    const selected = page.locator('#tree .tr.sel .nm');
    await page.keyboard.press('Home');
    assert.equal(await selected.textContent(), 'docs');
    await page.keyboard.press('ArrowRight');
    await page.locator('#tree li li .tr').first().waitFor();
    for (const [key, name] of [
        ['ArrowDown', 'another.txt'], ['ArrowDown', 'note.txt'], ['ArrowDown', 'file2.txt'],
        ['ArrowUp', 'note.txt'], ['ArrowLeft', 'docs'], ['End', 'file10.txt'], ['ArrowDown', 'docs'],
    ] as const) {
        await page.keyboard.press(key);
        assert.equal(await selected.textContent(), name);
    }
    const lists = card.commands.filter(op => op === 'ls').length;
    await page.locator('#srt').selectOption('size');
    assert.deepEqual(await page.locator('#tree > ul > li > .tr .nm').allTextContents(), ['docs', 'file10.txt', 'file2.txt']);
    assert.equal(await selected.textContent(), 'docs');
    assert.equal(card.commands.filter(op => op === 'ls').length, lists);
    await page.locator('#flt').fill('note');
    assert.deepEqual(await page.locator('#tree .nm:visible').allTextContents(), ['docs', 'note.txt']);
    await page.locator('#flt').fill('');
    await page.locator('#tree').focus();
    await page.keyboard.press('ArrowLeft');
    await page.keyboard.press('ArrowDown');
    assert.equal(await selected.textContent(), 'file10.txt');
    // Both actions happen before the asynchronous listing can arrive.
    // Joining the serial queue proves that the delayed reply had its turn.
    await page.evaluate(async () => {
        const row = document.querySelector<HTMLElement>('#tree .tr');
        if (!row) throw new Error('Missing root row');
        row.click();
        row.click();
        await (window as unknown as ConsolePage).api('hello --machine');
    });
    assert.equal(await page.locator('#tree li li .tr').count(), 0);
    await page.keyboard.press('ArrowDown');
    assert.equal(await selected.textContent(), 'file10.txt');
    const invalid = await page.evaluate(async () => {
        try { await (window as unknown as ConsolePage).listDir('/broken'); return false; }
        catch (error) { return String(error).includes('stalled'); }
    });
    assert.ok(invalid);
}

/** Round-trip enough data to cross both the reader and writer block boundaries. */
async function transfer(page: Page, card: Card): Promise<void> {
    for (const as_blob of [false, true]) {
        const bytes = await page.evaluate(async ({ path, as_blob }) => {
            const panel = window as unknown as ConsolePage;
            const result = await panel.getFile(path, undefined, undefined, as_blob);
            const bytes = result instanceof Blob ? new Uint8Array(await result.arrayBuffer()) : result;
            return { length: bytes.length, exact: bytes.every((byte, i) => byte === ((i * 17 + 3) & 255)) };
        }, { path, as_blob });
        assert.deepEqual(bytes, { length: fixture.length, exact: true });
        assert.deepEqual(card.ranges.slice(-3), ['bytes=0-65535', 'bytes=65536-131071', 'bytes=131072-131076']);
    }
    for (const mode of ['stale', 'wrong-range'] as const) {
        card.mode = mode;
        const failure = await page.evaluate(async path => {
            try { await (window as unknown as ConsolePage).getFile(path); return ''; }
            catch (error) { return String(error); }
        }, path);
        assert.ok(failure.includes('invalid range'), failure);
    }
    card.mode = 'regular';
    const index = card.commands.length;
    await page.evaluate(async ({ path, size }) => {
        const panel = window as unknown as ConsolePage;
        const data = Uint8Array.from({ length: size }, (_, i) => (17 * i + 3) & 255);
        let queued: Promise<string> | undefined;
        await panel.putFile(path, new File([data], 'test.bin'), () => { queued ??= panel.api('hello --machine'); });
        await queued;
        await panel.putFile(path, new Uint8Array(0));
    }, { path, size: fixture.length });
    const commands = card.commands.slice(index);
    const writes = Math.ceil(fixture.length / 1536);
    assert.deepEqual(commands.slice(0, writes + 5), [...Array(writes).fill('put'), 'close', 'crc', 'crc', 'crc', 'hello']);
    assert.deepEqual(commands.slice(-3), ['put', 'close', 'crc']);
    card.mode = 'crc-change';
    assert.ok(await page.evaluate(async path => {
        const panel = window as unknown as ConsolePage;
        const data = Uint8Array.from({ length: 65537 }, (_, i) => (17 * i + 3) & 255);
        try { await panel.putFile(path, data); return false; }
        catch (error) { return String(error).includes('verify failed') && String(error).includes('65536'); }
    }, path));
    card.mode = 'bad-crc';
    const rejected = await page.evaluate(async path => {
        try { await (window as unknown as ConsolePage).putFile(path, new Uint8Array(0)); return false; }
        catch (error) { return String(error).includes('verify failed'); }
    }, path);
    assert.ok(rejected);
    assert.equal(await page.locator('#banner').evaluate(node => node.classList.contains('on')), false);
    card.mode = 'regular';
}

const html = await Bun.file('firmware/components/sc_platform/web/console.html').text();
const browser = await chromium.launch({
    executablePath: process.env.CHROME ?? '/snap/bin/chromium', headless: true,
    args: ['--disable-dev-shm-usage', '--use-gl=angle', '--use-angle=vulkan', '--enable-features=Vulkan', '--ozone-platform=headless'],
});
try {
    for (const width of [1440, 390]) {
        const errors: string[] = [];
        const card = new Card();
        const page = await browser.newPage({ viewport: { width, height: 900 }, serviceWorkers: 'block' });
        try {
            page.setDefaultTimeout(15000);
            page.on('pageerror', error => errors.push(error.message));
            page.on('console', message => { if (message.type() === 'error') errors.push(message.text()); });
            page.on('requestfailed', request => errors.push(request.url()));
            await page.route('**/*', async route => {
                const request = route.request();
                const url = new URL(request.url());
                try {
                    assert.equal(url.origin, origin);
                    if (url.pathname === '/') return await route.fulfill({ contentType: 'text/html; charset=utf-8', body: html });
                    if (url.pathname === '/f') return await card.range(route);
                    assert.equal(url.pathname, '/api/cmd');
                    assert.equal(request.method(), 'POST');
                    await route.fulfill({ contentType: 'text/plain', body: card.command(request.postData() ?? '') });
                } catch (error) {
                    errors.push(String(error));
                    await route.abort();
                }
            });
            await page.goto(origin);
            await tree(page, card);
            await transfer(page, card);
            assert.deepEqual(errors, []);
            console.log(JSON.stringify({ type: 'result', test: true, width, bytes: fixture.length,
                successful_ranges_per_download: 3, writes_per_file: Math.ceil(fixture.length / 1536),
                bad_crc_rejected: true, stale_range_rejected: true, sort_reads: 0 }));
        } finally {
            await page.close();
            assert.ok(page.isClosed());
        }
    }
} finally {
    await browser.close();
}
