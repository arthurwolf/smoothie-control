<template>
 <div>
  <label v-if="screens.length>6" class="field">Find a screen
   <input v-model="search" type="search" placeholder="Title or path" :aria-label="'Filter '+label">
   <small role="status">{{ matches.length }} matching screens</small>
  </label>
  <label v-if="screens.length" class="field">Screen destination
   <select :aria-label="label" :value="path" @change="$emit('change',$event)">
    <option v-if="!selected" :value="path" disabled>{{ path ? 'Unavailable here · '+path : 'Choose a screen' }}</option>
    <option v-if="selected && !matches.includes(selected)" :value="selected.path">Current · {{ selected.title }} · {{ selected.path }}</option>
    <option v-for="screen in matches" :key="screen.path" :value="screen.path">
     {{ screen.title || screen.path }}{{ screen.title && screen.title !== screen.path ? ' · '+screen.path : '' }}
    </option>
   </select>
  </label>
  <details v-if="manual && screens.length">
   <summary>Enter a package path</summary>
   <label class="field">Package screen path
    <input :value="path" @input="$emit('input',$event)">
   </label>
  </details>
  <label v-if="!screens.length" class="field">Package screen path
   <input :aria-label="label" :value="path" @input="$emit('input',$event)">
   <small>Screen list unavailable. Check this path before using the shortcut.</small>
  </label>
 </div>
</template>
<script setup lang="ts">
import {computed,ref} from 'vue';
const props=defineProps<{
 screens:readonly {path:string;title:string}[];
 path:string;
 label:string;
 manual?:boolean;
}>();
defineEmits<{change:[event:Event];input:[event:Event]}>();
const search=ref('');
const matches=computed(()=>{
 const query=props.screens.length>6?search.value.trim().toLowerCase():'';
 return query?props.screens.filter(screen=>(screen.title+' '+screen.path).toLowerCase().includes(query)):props.screens;
});
const selected=computed(()=>props.screens.find(screen=>screen.path===props.path));
</script>
