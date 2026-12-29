// External
import type { AssetMetrics, AssetReference, Result, ScError } from '@smoothie-control/contracts';
// Ours
import { success, failure, boundary_error } from '../result';
import type { ContentFiles } from '../content/content_files';
import { ReadGate } from '../content/read_gate';
import { media_type_for, supports_raster } from '../content/media_types';

const MAX_IMAGE_BYTES = 16 * 1024 * 1024;
const MAX_RETAINED_BYTES = 64 * 1024 * 1024;
const MAX_ENTRIES = 1024;

export interface DecodedAsset {
    readonly image: ImageBitmap;
    readonly url: string;
    readonly width: number;
    readonly height: number;
}
interface Entry {
    refs: number;
    promise: Promise<Result<DecodedAsset>>;
    decoded?: DecodedAsset;
    byte_length: number;
    controller: AbortController;
}
interface ImageRequest {
    reference: AssetReference;
    key: string;
    media_type: string;
    entry: Entry;
}

/** Reference-counted raster images. Map iteration visits the least recently
 * acquired entries first. A pinned entry cannot be evicted to make room. */
export class AssetCache {
    private readonly decoders = new ReadGate(8, MAX_ENTRIES);
    private readonly entries = new Map<string, Entry>();
    private readonly metrics = new Map<string, AssetMetrics>();
    private pixels = 0;
    private pending_pixels = 0;
    private pending_bytes = 0;
    private compressed_bytes = 0;
    private disposed = false;

    constructor(
        private readonly content_files: Pick<ContentFiles, 'read' | 'generation'>,
        private readonly decode: (blob: Blob) => Promise<ImageBitmap>,
        private readonly urls: Pick<typeof URL, 'createObjectURL' | 'revokeObjectURL'>,
        private readonly max_pixels: number,
        private readonly changed: (reference: AssetReference) => void,
        private readonly report: (error: ScError) => void = () => undefined,
    ) {}

    /** Full imports retire all paths. An ordinary edit retires only that file. */
    generation(interface_id: string, path?: string): number {
        return this.content_files.generation(interface_id, path);
    }

    /** Identify one version of a file without retaining its bytes. */
    private key(reference: AssetReference): string {
        const { interface_id, path } = reference;
        return interface_id + '\0' + path + '\0' + this.generation(interface_id, path);
    }

    /** Only report dimensions for the currently stored version. */
    metrics_for(reference: AssetReference): AssetMetrics | undefined {
        return this.metrics.get(this.key(reference));
    }

    /** All waiters share one decode. Each successful lease needs one release. */
    async acquire(reference: AssetReference, signal?: AbortSignal): Promise<Result<{ asset: DecodedAsset; release: () => void }>> {
        if (this.disposed) return failure('disposed', 'Asset cache is closed.', false);
        if (signal?.aborted) return failure('cancelled', 'Image request retired.');
        const key = this.key(reference);
        let entry = this.entries.get(key);
        if (!entry) {
            const media_type = media_type_for(reference.path);
            if (!supports_raster(media_type)) return failure('unsupported_image', 'Package image format is unsupported; use bounded raster assets.', false);
            if (!this.make_room({ slots: 1 })) return failure('asset_cache_limit', 'Too many live decoded assets.', false);
            entry = {
                refs: 0, byte_length: 0, controller: new AbortController(),
                promise: Promise.resolve(failure('asset_loading', 'Image decode not started.')),
            };
            entry.promise = this.load({ reference, key, media_type, entry })
                .catch(error => ({ ok: false as const, error: boundary_error(error, 'Acquire decoded asset') }));
        } else {
            this.entries.delete(key);
        }
        this.entries.set(key, entry);
        const held = entry;
        ++held.refs;
        let released = false;
        const release = (): void => {
            if (released) return;
            released = true;
            if (--held.refs === 0 && (!held.decoded || this.key(reference) !== key)) this.remove(key, held);
        };
        // A waiter owns one reference. Only the final cancellation can retire
        // a shared read. A native decode already in progress closes in load().
        const result = signal && !held.decoded
            ? await this.wait_for_image({ held, signal, release })
            : await held.promise;
        if (!result.ok) {
            release();
            if (!held.refs && held.decoded) this.remove(key, held);
            return result;
        }
        if (signal?.aborted || this.disposed || this.key(reference) !== key) {
            release();
            return failure('cancelled', 'Image no longer current.');
        }
        return success({ asset: result.value, release });
    }

    /** Return promptly on navigation even if a platform decoder cannot stop. */
    private async wait_for_image({ held, signal, release }: {
        held: Entry; signal: AbortSignal; release: () => void;
    }): Promise<Result<DecodedAsset>> {
        let abort!: () => void;
        const cancelled = new Promise<Result<DecodedAsset>>(resolve => {
            abort = () => {
                release();
                resolve(failure('cancelled', 'Image request retired.'));
            };
            signal.addEventListener('abort', abort, { once: true });
        });
        try {
            return await Promise.race([held.promise, cancelled]);
        } finally {
            signal.removeEventListener('abort', abort);
        }
    }

    /** Budget compressed bytes and pixels before starting the native decoder. */
    private async load({ reference, key, media_type, entry }: ImageRequest): Promise<Result<DecodedAsset>> {
        const signal = entry.controller.signal;
        const slot = await this.decoders.enter(signal);
        if (!slot.ok) return slot;
        let reserved_pixels = 0;
        let reserved_bytes = 0;
        let image: ImageBitmap | undefined;
        try {
            if (signal.aborted) return failure('cancelled', 'Image read retired.');
            const read = await this.content_files.read(reference.interface_id, reference.path, MAX_IMAGE_BYTES, signal);
            if (!read.ok) return read;
            if (signal.aborted || this.key(reference) !== key) return failure('cancelled', 'Image read retired.');
            const bytes = read.value;
            const size = bytes.byteLength;
            const dimensions = raster_dimensions(bytes, media_type);
            if (!dimensions.ok) return dimensions;
            const pixels = dimensions.value.width * dimensions.value.height;
            if (size + this.pending_bytes > MAX_RETAINED_BYTES) return failure('asset_memory_limit', 'Pending image bytes exceed host limits.', false);
            if (!this.make_room({ pixels, bytes: size })) return failure('pixel_limit', 'Live images exceed host memory limits.', false);
            this.pending_bytes += reserved_bytes = size;
            this.pending_pixels += reserved_pixels = pixels;
            const view = bytes.buffer instanceof ArrayBuffer
                ? new Uint8Array(bytes.buffer, bytes.byteOffset, size) : new Uint8Array(bytes);
            const blob = new Blob([view], { type: media_type });
            image = await this.decode(blob);
            if (signal.aborted || this.key(reference) !== key) return failure('cancelled', 'Image decode retired.');
            this.pending_pixels -= reserved_pixels;
            this.pending_bytes -= reserved_bytes;
            reserved_pixels = reserved_bytes = 0;
            const actual = image.width * image.height;
            if (!actual || !this.make_room({ pixels: actual, bytes: size })) {
                return failure('pixel_limit', 'Decoded image exceeds host memory limits.', false);
            }
            const { width, height } = image;
            const url = this.urls.createObjectURL(blob);
            entry.decoded = { image, url, width, height };
            entry.byte_length = size;
            image = undefined;
            this.pixels += actual;
            this.compressed_bytes += size;
            this.metrics.set(key, { width, height });
            this.changed(reference);
            return success(entry.decoded);
        } catch (error) {
            return { ok: false, error: boundary_error(error, 'Decode package image') };
        } finally {
            this.pending_pixels -= reserved_pixels;
            this.pending_bytes -= reserved_bytes;
            slot.value();
            image?.close();
        }
    }

    /** Refuse intrinsically oversized images without discarding other files. */
    private make_room({ slots = 0, pixels = 0, bytes = 0 }: { slots?: number; pixels?: number; bytes?: number }): boolean {
        const pixel_limit = this.max_pixels - pixels - this.pending_pixels;
        const byte_limit = MAX_RETAINED_BYTES - bytes - this.pending_bytes;
        if (pixel_limit < 0 || byte_limit < 0) return false;
        const fits = (): boolean => this.entries.size + slots <= MAX_ENTRIES && this.pixels <= pixel_limit && this.compressed_bytes <= byte_limit;
        if (fits()) return true;
        for (const [key, entry] of this.entries) {
            if (entry.refs) continue;
            this.remove(key, entry);
            if (fits()) return true;
        }
        return false;
    }

    /** Release the underlying bitmap and its object URL exactly once. */
    private remove(key: string, entry: Entry): void {
        if (this.entries.get(key) !== entry) return;
        this.entries.delete(key);
        this.metrics.delete(key);
        entry.controller.abort();
        if (!entry.decoded) return;
        this.pixels -= entry.decoded.width * entry.decoded.height;
        this.compressed_bytes -= entry.byte_length;
        try {
            try { entry.decoded.image.close(); }
            finally { this.urls.revokeObjectURL(entry.decoded.url); }
        } catch (error) { this.report(boundary_error(error, 'Release decoded image')); }
    }

    /** Retire pending work before releasing resident entries. */
    dispose(): void {
        this.disposed = true;
        this.decoders.dispose();
        for (const [key, entry] of this.entries) this.remove(key, entry);
    }
}
/** Only PNG/JPEG/GIF dimensions are admitted until other headers are bounded too. */
function raster_dimensions(bytes:Uint8Array,type:string):Result<AssetMetrics>{
 const view=new DataView(bytes.buffer,bytes.byteOffset,bytes.byteLength);let width=0,height=0;
 if(type==='image/png'&&bytes.length>=24&&view.getUint32(0)===0x89504e47){width=view.getUint32(16);height=view.getUint32(20);}
 else if(type==='image/gif'&&bytes.length>=10&&view.getUint32(0)===0x47494638&&(view.getUint16(4)===0x3761||view.getUint16(4)===0x3961)){width=view.getUint16(6,true);height=view.getUint16(8,true);}
 else if(type==='image/jpeg'&&bytes.length>=4&&view.getUint16(0)===0xffd8){let offset=2;while(offset+4<=bytes.length){if(bytes[offset]!==255)break;const marker=bytes[offset+1]??0;offset+=2;if(marker===0xd9||marker===0xda)break;if(marker===0x01||(marker>=0xd0&&marker<=0xd7))continue;const length=view.getUint16(offset);if(length<2||offset+length>bytes.length)break;if([0xc0,0xc1,0xc2,0xc3,0xc5,0xc6,0xc7,0xc9,0xca,0xcb,0xcd,0xce,0xcf].includes(marker)&&length>=7){height=view.getUint16(offset+3);width=view.getUint16(offset+5);break;}offset+=length;}}
 else return failure('unsupported_image_header','This image header cannot be bounded before decode. Use PNG, JPEG or GIF.',false);
 return width>0&&height>0 ? success({width,height}):failure('invalid_image','Invalid or missing image dimensions.',false);
}
