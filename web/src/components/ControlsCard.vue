<template>
 <aside class="controls-card" :class="{'is-collapsed':is_collapsed,'is-windowed':windowed}" aria-label="Simulated panel controls">
  <button type="button" class="controls-header" :aria-expanded="!is_collapsed" aria-controls="controls-body" :disabled="windowed" @click="toggle_collapsed">
   <IconDeviceGamepad2 :size="18" aria-hidden="true"/><span class="controls-title">Controls</span><span class="controls-current">{{ current_label }}</span>
   <template v-if="!windowed"><IconChevronUp v-if="collapsed" :size="17" aria-hidden="true"/><IconChevronDown v-else :size="17" aria-hidden="true"/></template>
  </button>
  <div v-show="!is_collapsed" id="controls-body" class="controls-body">
   <div class="scheme-switch" role="group" aria-label="Control scheme">
    <button v-for="option in SCHEME_OPTIONS" :key="option.id" type="button" :aria-pressed="scheme===option.id" :title="option.detail" @click="select_scheme(option.id)"><component :is="option.icon" :size="16" aria-hidden="true"/>{{ option.label }}</button>
   </div>
   <p v-if="scheme==='two_button'" class="controls-note control-targets">
    <span :title="targets?.click">Click · {{ targets?.click || 'Outlined control' }}</span>
    <span :title="targets?.next">Next · {{ targets?.next || 'Following control' }}</span>
    <span>{{ note }}</span>
   </p>
   <p v-else class="controls-note">{{ note }}</p>
   <div v-if="scheme==='encoder'" class="pad pad-encoder">
    <ControlKey class="slot-ccw" button="ccw" label="Turn left" :shortcut="shortcuts.ccw" :icon="IconRotate2" :lit="lit.has('ccw')" @down="pointer_down('ccw',$event)" @up="pointer_up('ccw',$event)" @tap="tap('ccw')"/>
    <EncoderDial class="slot-dial" :angle="dial_angle" @detent="detent"/>
    <ControlKey class="slot-cw" button="cw" label="Turn right" :shortcut="shortcuts.cw" :icon="IconRotateClockwise2" :lit="lit.has('cw')" @down="pointer_down('cw',$event)" @up="pointer_up('cw',$event)" @tap="tap('cw')"/>
    <ControlKey class="slot-click" button="click" label="Click" :shortcut="shortcuts.click" :icon="IconClick" :lit="lit.has('click')" @down="pointer_down('click',$event)" @up="pointer_up('click',$event)" @tap="tap('click')"/>
    <ControlKey class="slot-back" button="back" label="Back" :shortcut="shortcuts.back" :icon="IconArrowBackUp" :lit="lit.has('back')" @down="pointer_down('back',$event)" @up="pointer_up('back',$event)" @tap="tap('back')"/>
   </div>
   <div v-else-if="scheme==='cross'" class="pad pad-cross">
    <ControlKey class="slot-up" button="up" label="Up" :shortcut="shortcuts.up" :icon="IconArrowUp" :lit="lit.has('up')" @down="pointer_down('up',$event)" @up="pointer_up('up',$event)" @tap="tap('up')"/>
    <ControlKey class="slot-left" button="left" label="Left" :shortcut="shortcuts.left" :icon="IconArrowLeft" :lit="lit.has('left')" @down="pointer_down('left',$event)" @up="pointer_up('left',$event)" @tap="tap('left')"/>
    <ControlKey class="slot-right" button="right" label="Right" :shortcut="shortcuts.right" :icon="IconArrowRight" :lit="lit.has('right')" @down="pointer_down('right',$event)" @up="pointer_up('right',$event)" @tap="tap('right')"/>
    <ControlKey class="slot-down" button="down" label="Down" :shortcut="shortcuts.down" :icon="IconArrowDown" :lit="lit.has('down')" @down="pointer_down('down',$event)" @up="pointer_up('down',$event)" @tap="tap('down')"/>
    <ControlKey class="slot-click" button="click" label="Click" :shortcut="shortcuts.click" :icon="IconClick" :lit="lit.has('click')" @down="pointer_down('click',$event)" @up="pointer_up('click',$event)" @tap="tap('click')"/>
    <ControlKey class="slot-back" button="back" label="Back" :shortcut="shortcuts.back" :icon="IconArrowBackUp" :lit="lit.has('back')" @down="pointer_down('back',$event)" @up="pointer_up('back',$event)" @tap="tap('back')"/>
   </div>
   <div v-else-if="scheme==='two_button'" class="pad pad-two">
    <ControlKey class="slot-next" button="next" label="Next" :shortcut="shortcuts.next" :icon="IconPlayerTrackNext" :lit="lit.has('next')" @down="pointer_down('next',$event)" @up="pointer_up('next',$event)" @tap="tap('next')"/>
    <ControlKey class="slot-click" button="click" label="Click" :shortcut="shortcuts.click" :icon="IconClick" :lit="lit.has('click')" @down="pointer_down('click',$event)" @up="pointer_up('click',$event)" @tap="tap('click')"/>
    <button type="button" class="chord-key" :class="{'is-lit':chord_lit}" tabindex="-1" aria-label="Next and Click together, Back" @pointerdown="chord_down" @pointerup="chord_up" @pointercancel="chord_up" @lostpointercapture="chord_up" @click="on_chord_click" @contextmenu.prevent><IconArrowBackUp :size="18" aria-hidden="true"/><span class="key-label">Back</span><kbd class="key-shortcut">Esc</kbd></button>
   </div>
  </div>
 </aside>
</template>
<script setup lang="ts">
// External
import { computed, type Component } from 'vue';
import { IconDeviceGamepad2, IconChevronUp, IconChevronDown, IconCircleOff, IconRotateClockwise2, IconRotate2, IconArrowBackUp, IconClick, IconArrowUp, IconArrowDown, IconArrowLeft, IconArrowRight, IconPlayerTrackNext, IconCircleDot, IconArrowsMove } from '@tabler/icons-vue';
// Ours
import { BUTTON_SHORTCUTS, is_active_scheme } from '@smoothie-control/browser-platform';
import type { ControlScheme } from '@smoothie-control/contracts';
import { use_shell } from '../stores/shell';
import { use_controls } from '../composables/use_controls';
import ControlKey from './ControlKey.vue';
import EncoderDial from './EncoderDial.vue';

interface SchemeOption { readonly id: ControlScheme; readonly label: string; readonly detail: string; readonly icon: Component }
const SCHEME_OPTIONS: readonly SchemeOption[] = [
 { id: 'encoder', label: 'Encoder', detail: 'Rotary encoder with click and back buttons', icon: IconCircleDot },
 { id: 'cross', label: 'Cross', detail: 'Four direction keys with click and back', icon: IconArrowsMove },
 { id: 'two_button', label: '2 buttons', detail: 'Next and Click; both together are Back', icon: IconPlayerTrackNext },
 { id: 'none', label: 'Off', detail: 'Touch and pointer only, no key hints', icon: IconCircleOff },
];
const NOTES: Readonly<Record<ControlScheme, string>> = {
 encoder: 'Up and Down follow the control order. Enter selects. Escape goes back. You can also drag or scroll the dial.',
 cross: 'Use the arrows to navigate. Enter selects. Escape goes back.',
 two_button: 'Tap Back or hold Next and Click together.',
 none: 'Focus the panel to use arrows for direction or Tab for sequence. Hardware hints are hidden.',
};

const props = defineProps<{ windowed?: boolean }>();
const { scheme, collapsed, lit, chord_lit, dial_angle, select_scheme, toggle_collapsed, pointer_down, pointer_up, chord_down, chord_up, detent, tap, tap_chord } = use_controls();
const is_collapsed = computed(() => collapsed.value && !props.windowed);
const shortcuts = computed(() => is_active_scheme(scheme.value) ? BUTTON_SHORTCUTS[scheme.value] : {});
const shell = use_shell();
const targets = computed(() => shell.snapshot?.two_button_targets);
const note = computed(() => NOTES[scheme.value]);
const current_label = computed(() => SCHEME_OPTIONS.find(option => option.id === scheme.value)?.label ?? '');

/** A click without a pointer (assistive technology) on the chord key presses and releases both buttons. */
function on_chord_click(event: MouseEvent): void {
 if (event.detail === 0) tap_chord();
}
</script>
