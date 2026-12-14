import { defineConfig } from 'vite';
import vue from '@vitejs/plugin-vue';
export default defineConfig({ plugins: [vue()], server: { host: '127.0.0.1', strictPort: true }, base: process.env.SMOOTHIE_WEB_BASE ?? '/', build: { target: 'es2022' }, worker: { format: 'es' } });
