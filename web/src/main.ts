import { createApp } from 'vue';
import { createPinia } from 'pinia';
import PrimeVue from 'primevue/config';
import App from './App.vue';
import './styles/tokens.css';
import './styles/shell.css';
const shell=createApp(App);shell.use(createPinia());shell.use(PrimeVue,{unstyled:true});
shell.config.errorHandler=()=>{const root=document.getElementById('app');if(root){const error=document.createElement('p');error.setAttribute('role','alert');error.textContent='The browser interface encountered an error. Reload explicitly to recover; machine command outcomes may need reconciliation.';root.prepend(error);}};
shell.mount('#app');
