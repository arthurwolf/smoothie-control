<template>
    <svg aria-hidden="true" :viewBox="'0 0 ' + width + ' ' + height" preserveAspectRatio="xMidYMid meet">
        <rect v-for="(box, index) in boxes" :key="index" v-bind="box" rx="4" vector-effect="non-scaling-stroke" />
    </svg>
</template>
<script setup lang="ts">
import type { ChangeBox } from './city_changes';
defineProps<{ boxes: ChangeBox[]; width: number; height: number }>();
</script>
<style scoped>
svg { position:absolute; inset:0; width:100%; height:100%; pointer-events:none; opacity:0 }
rect { fill:#ffcf5317; stroke:#ffda69; stroke-width:2; filter:drop-shadow(0 1px 2px #0e0e0e) }
</style>
