import { defineConfig } from 'vite';
import { resolve } from 'node:path';
export default defineConfig({ root: resolve(import.meta.dirname), base: './', build: { target: 'es2022', outDir: resolve(import.meta.dirname, '../../shots-dist'), emptyOutDir: true } });
