function toDataUrl(blob: Blob): Promise<string> {
    return new Promise((resolve, reject) => {
        const reader = new FileReader();
        reader.onload = () => resolve(String(reader.result));
        reader.onerror = () => reject(reader.error);
        reader.readAsDataURL(blob);
    });
}

/** Capture the current DOM scene, including live scroll, canvas and decoded assets. */
export async function captureScene(surface: HTMLElement): Promise<string> {
    const clone = surface.cloneNode(true) as HTMLElement;
    const originals = [surface, ...surface.querySelectorAll<HTMLElement>('*')];
    const copies = [clone, ...clone.querySelectorAll<HTMLElement>('*')];
    const embeds = new Map<string, Promise<string>>();
    function embed(url: string): Promise<string> {
        if (url.startsWith('data:')) return Promise.resolve(url);
        const existing = embeds.get(url);
        if (existing) return existing;
        const loading = fetch(url).then(response => response.blob()).then(toDataUrl);
        embeds.set(url, loading);
        return loading;
    }
    await Promise.all(originals.map(async (element, index) => {
        let copy = copies[index]!;
        if (element instanceof HTMLCanvasElement) {
            const image = document.createElement('img');
            image.src = element.toDataURL();
            copy.replaceWith(image);
            copy = image;
        } else if (element instanceof HTMLImageElement && element.currentSrc) {
            (copy as HTMLImageElement).src = await embed(element.currentSrc);
        } else if (element instanceof HTMLInputElement) {
            copy.setAttribute('value', element.type === 'password' ? '' : element.value);
        }
        const style = getComputedStyle(element);
        const inherited = ['background-color', 'border-radius', 'box-sizing', 'color', 'font', 'outline', 'outline-offset'];
        for (const property of new Set([...copy.style, ...inherited])) {
            const value = style.getPropertyValue(property);
            if (!value.includes('url("blob:')) {
                copy.style.setProperty(property, value);
                continue;
            }
            const urls = Array.from(value.matchAll(/url\("(blob:[^"]+)"\)/g), match => match[1]!);
            let embedded = value;
            for (const url of urls) embedded = embedded.replaceAll(url, await embed(url));
            copy.style.setProperty(property, embedded);
        }
    }));
    clone.style.margin = '0';
    clone.style.transform = 'none';
    clone.setAttribute('xmlns', 'http://www.w3.org/1999/xhtml');
    const width = surface.offsetWidth;
    const height = surface.offsetHeight;
    const svg = '<svg xmlns="http://www.w3.org/2000/svg" width="' + width + '" height="' + height +
        '"><foreignObject width="100%" height="100%">' + new XMLSerializer().serializeToString(clone) +
        '</foreignObject></svg>';
    const svgBlob = new Blob([svg], { type: 'image/svg+xml' });
    const data = await toDataUrl(svgBlob);
    try {
        const image = new Image();
        image.src = data;
        await image.decode();
        const scale = Math.min(1, 1500 / Math.max(width, height));
        const canvas = document.createElement('canvas');
        canvas.width = Math.max(1, Math.round(width * scale));
        canvas.height = Math.max(1, Math.round(height * scale));
        canvas.getContext('2d')!.drawImage(image, 0, 0, canvas.width, canvas.height);
        return canvas.toDataURL('image/png');
    } catch {
        return data;
    }
}
