<script setup lang="ts">
import { ref } from 'vue'
import BoardView from './lab/BoardView.vue'
import BootConsole from './lab/BootConsole.vue'
import UartTrace from './lab/UartTrace.vue'

const tabs = [
  { label: '开发板', icon: 'M5 5h14v14H5zM9 9h6v6H9zM9 2v3m6-3v3M9 19v3m6-3v3M2 9h3m-3 6h3m14-6h3m-3 6h3' },
  { label: '开机终端', icon: 'M3 4h18v16H3zM7 9l3 3-3 3m6 0h4' },
  { label: '串口波形', icon: 'M2 16h4V7h6v9h6V7h4' },
]
const active = ref(0)
const buttons = ref<HTMLButtonElement[]>([])
let swipe: { id: number; x: number; y: number } | null = null
function select(index: number, focus = false) {
  active.value = (index + tabs.length) % tabs.length
  if (focus) buttons.value[active.value]?.focus()
}
function down(e: PointerEvent) {
  if (!e.isPrimary || e.button !== 0) return
  swipe = { id: e.pointerId, x: e.clientX, y: e.clientY }
}
function up(e: PointerEvent) {
  if (!swipe || e.pointerId !== swipe.id) return
  const dx = e.clientX - swipe.x,
    dy = e.clientY - swipe.y
  swipe = null
  if (Math.abs(dx) > 44 && Math.abs(dx) > Math.abs(dy) * 1.6) select(active.value + (dx > 0 ? 1 : -1))
}
</script>

<template>
  <section
    class="lab"
    aria-label="RK 交互实验台"
    @pointerdown="down"
    @pointerup="up"
    @pointercancel="swipe = null"
    @pointerleave="swipe = null"
  >
    <header>
      <div
        role="tablist"
        aria-label="实验画面"
        @keydown.left.prevent="select(active - 1, true)"
        @keydown.right.prevent="select(active + 1, true)"
        @keydown.home.prevent="select(0, true)"
        @keydown.end.prevent="select(tabs.length - 1, true)"
      >
        <button
          v-for="(tab, i) in tabs"
          :id="`view-${i}`"
          :key="i"
          ref="buttons"
          type="button"
          role="tab"
          :aria-selected="active === i"
          :aria-controls="`panel-${i}`"
          :tabindex="active === i ? 0 : -1"
          @click="select(i)"
        >
          <svg viewBox="0 0 24 24" aria-hidden="true"><path :d="tab.icon" /></svg>{{ tab.label }}
        </button>
      </div>
      <nav aria-label="切换画面">
        <button type="button" aria-label="上一屏" @click="select(active - 1)">
          <svg viewBox="0 0 24 24"><path d="M15 6l-6 6 6 6" /></svg>
        </button>
        <button type="button" aria-label="下一屏" @click="select(active + 1)">
          <svg viewBox="0 0 24 24"><path d="M9 6l6 6-6 6" /></svg>
        </button>
      </nav>
    </header>
    <div class="stage">
      <div
        v-for="(tab, i) in tabs"
        v-show="i === active"
        :id="`panel-${i}`"
        :key="i"
        class="pane"
        role="tabpanel"
        :aria-labelledby="`view-${i}`"
      >
        <BoardView v-if="i === 0" @swipe="select(active + $event)" />
        <BootConsole v-else-if="i === 1 && active === 1" />
        <UartTrace v-else-if="i === 2" />
      </div>
    </div>
    <div class="slide-bar">
      <span class="dots" aria-hidden="true"
        ><i v-for="(_, i) in tabs" :key="i" :class="{ active: i === active }"
      /></span>
      <button type="button" @click="select(active + 1)">
        右滑查看{{ tabs[(active + 1) % tabs.length].label }}
        <svg viewBox="0 0 24 24"><path d="M3 12h17m-6-6 6 6-6 6" /></svg>
      </button>
    </div>
  </section>
</template>

<style scoped>
.lab {
  --paper: color-mix(in srgb, var(--vp-c-bg-elv) 70%, var(--vp-c-bg-soft));
  --grid: color-mix(in srgb, var(--vp-c-text-2) 11%, transparent);
  width: 100%;
  min-width: 0;
  max-width: 700px;
  text-align: left;
  border: 1px solid var(--vp-c-border);
  background: var(--paper);
  border-radius: 12px;
  color: var(--vp-c-text-1);
  box-shadow:
    0 14px 35px -20px #15272145,
    0 3px 0 var(--vp-c-divider);
  overflow: hidden;
  touch-action: pan-y;
  user-select: none;
  isolation: isolate;
}
header,
nav,
[role='tablist'],
button,
.slide-bar,
.dots {
  display: flex;
  align-items: center;
}
header,
.slide-bar {
  justify-content: space-between;
  padding: 0 14px;
}
header {
  background: var(--vp-c-bg-elv);
  border-bottom: 1px solid var(--vp-c-divider);
}
button {
  font-size: 13px;
  font-weight: 550;
  color: var(--vp-c-text-2);
  cursor: pointer;
  justify-content: center;
  gap: 7px;
  white-space: nowrap;
}
button:hover,
button[aria-selected='true'] {
  color: var(--vp-c-brand-1);
}
button[role='tab'] {
  height: 48px;
  padding: 0 13px;
  position: relative;
}
button[aria-selected='true']::after {
  content: '';
  height: 3px;
  position: absolute;
  bottom: -1px;
  left: 5px;
  right: 5px;
  background: currentColor;
}
svg {
  width: 17px;
  height: 17px;
  fill: none;
  stroke: currentColor;
  stroke-width: 1.8;
  stroke-linecap: round;
  stroke-linejoin: round;
}
nav button {
  width: 30px;
  height: 32px;
}
.stage {
  height: clamp(354px, 32vw, 428px);
  position: relative;
  overflow: hidden;
}
.pane {
  position: absolute;
  inset: 0;
  animation: show-lab 0.28s ease-out;
}
@keyframes show-lab {
  from {
    opacity: 0.45;
    transform: translateX(-12px);
  }
}
.slide-bar {
  height: 33px;
  background: var(--vp-c-bg-elv);
  padding: 0 18px;
  border-top: 1px solid var(--vp-c-divider);
  cursor: ew-resize;
}
.dots {
  gap: 5px;
}
.dots i {
  background: var(--vp-c-border);
  border-radius: 3px;
  height: 4px;
  width: 6px;
}
.dots .active {
  width: 19px;
  background: var(--vp-c-brand-1);
}
.slide-bar button {
  font-size: 11px;
  height: 100%;
  font-weight: 500;
}
.slide-bar svg {
  width: 15px;
}
@media (max-width: 959px) {
  .stage {
    height: clamp(322px, 66vw, 435px);
  }
}
@media (max-width: 540px) {
  header {
    padding: 0 5px;
  }
  button[role='tab'] {
    height: 43px;
    font-size: 12px;
    padding: 0 7px;
    gap: 4px;
  }
  svg {
    width: 15px;
  }
  nav button {
    width: 25px;
  }
  .slide-bar {
    padding: 0 12px;
  }
}
@media (max-width: 375px) {
  [role='tab'] svg {
    display: none;
  }
}
@media (prefers-reduced-motion: reduce) {
  .pane {
    animation: none;
  }
}
</style>
