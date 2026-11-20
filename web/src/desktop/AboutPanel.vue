<template>
 <section class="sw-card"><h2><IconInfoCircle :size="20" aria-hidden="true"/>About</h2>
  <dl v-if="desktop.info" class="about"><dt>Application</dt><dd>{{ desktop.info.name }} {{ desktop.info.version }}</dd><dt>Electron</dt><dd>{{ desktop.info.electron }}</dd><dt>Chromium</dt><dd>{{ desktop.info.chrome }}</dd><dt>Node</dt><dd>{{ desktop.info.node }}</dd><dt>Platform</dt><dd>{{ desktop.info.platform }} · {{ desktop.info.arch }}</dd><dt>Settings folder</dt><dd class="mono">{{ desktop.info.user_data }}</dd></dl>
  <div class="actions"><button @click="desktop.bridge.app.devtools()">Developer tools</button><button @click="desktop.bridge.app.reload()">Reload interface runtime</button></div>
 </section>
</template>
<script setup lang="ts">
import { IconInfoCircle } from '@tabler/icons-vue';
import { use_desktop } from './store';
const desktop = use_desktop();
</script>
