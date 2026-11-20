import { createApp } from 'vue';
import { createPinia } from 'pinia';
import PrimeVue from 'primevue/config';
import App from './App.vue';
import './styles/tokens.css';
import './styles/shell.css';
/** The Electron preload script exposes this bridge; the plain browser build never has it. */
const desktop_shell=(window as Window&{smoothieDesktop?:unknown}).smoothieDesktop!==undefined;
async function root_component(){
 if(!desktop_shell)return App;
 await import('./desktop/desktop.css');
 return (await import('./desktop/DesktopApp.vue')).default;
}
void root_component().then(root=>{
const shell=createApp(root);shell.use(createPinia());shell.use(PrimeVue,{unstyled:true});
shell.config.errorHandler=()=>{const host=document.getElementById('app');if(host){const error=document.createElement('p');error.setAttribute('role','alert');error.textContent='The browser interface encountered an error. Reload explicitly to recover; machine command outcomes may need reconciliation.';host.prepend(error);}};
shell.mount('#app');
});
