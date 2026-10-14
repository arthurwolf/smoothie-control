<template>
 <details class="tool-panel"><summary><IconInfoCircle :size="20" aria-hidden="true"/>Diagnostics</summary>
  <p>Records describe browser and service failures. Command payloads and credentials are not logged.</p>
  <ul class="diagnostics"><li v-for="(record,index) in shell.snapshot?.diagnostics ?? []" :key="index"><strong>{{ record.component }} · {{ record.operation }}</strong><p>{{ record.message }}</p><small>{{ Math.round(record.now_ms) }} ms after page start · {{ record.code }} · {{ record.count }} occurrence{{ record.count === 1 ? '' : 's' }}<span v-if="record.request_id !== undefined"> · request {{ record.request_id }} in session {{ record.session_id }}</span></small></li></ul>
  <p v-if="!shell.snapshot?.diagnostics.length">No diagnostic records in this page session.</p>
 </details>
</template>
<script setup lang="ts">
import { IconInfoCircle } from '@tabler/icons-vue';
import { use_shell } from '../stores/shell';
const shell=use_shell();
</script>
