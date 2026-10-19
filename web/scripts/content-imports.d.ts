/** Tools execute in Bun; import only the Vite content API they inspect.
 * Importing vite/client would merge incompatible Bun/Vite hot-reload and env globals.
 */
interface ImportMeta { readonly glob: import('vite/types/importGlob.d.ts').ImportGlobFunction; }
declare module '*.css';
declare module '*.vue' {
 import type {DefineComponent} from 'vue';
 const component: DefineComponent;
 export default component;
}
