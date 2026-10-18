import { defineConfig } from 'vite';
import vue from '@vitejs/plugin-vue';
import { resolve } from 'node:path';
export default defineConfig({root:resolve('web'),plugins:[vue()],build:{target:'es2022',outDir:'dist-redesign',rollupOptions:{input:{production:resolve('web/index.html'),qualification:resolve('web/scripts/interface-redesign-harness/index.html')}}},worker:{format:'es'}});
