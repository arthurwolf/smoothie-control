import { defineConfig } from 'vite';
import vue from '@vitejs/plugin-vue';
export default defineConfig({ base: '/review/', plugins: [vue()], build: { target: 'es2022' } });
