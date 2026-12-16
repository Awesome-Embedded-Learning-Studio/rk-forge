<script setup lang="ts">
import { onMounted, onUnmounted, reactive, ref, shallowRef } from 'vue'
import { withBase } from 'vitepress'
import { boardRenderer, parts, type Point, type View } from './board'

const canvas = ref<HTMLCanvasElement>()
const pins = shallowRef<(Point & { visible: boolean })[]>([])
const selected = ref(0)
const hover = ref(-1)
const callout = ref(false)
const initial = { turn: -0.29, tilt: 0.79, zoom: 1 }
const view = reactive({ ...initial })
const minZoom = 0.7,
  maxZoom = 1.1
let renderer: ReturnType<typeof boardRenderer> | undefined
let frame = 0
let observer: ResizeObserver | undefined
let drag:
  | { x: number; y: number; view: View; id: number; moved: boolean; part: number; start: number }
  | undefined
const dragging = ref(false)
const showPins = ref(true)
const emit = defineEmits<{ swipe: [delta: number] }>()
function redraw() {
  if (!frame)
    frame = requestAnimationFrame(() => {
      frame = 0
      const next = renderer?.draw(view, dragging.value)
      if (next) pins.value = next
    })
}
onMounted(() => {
  if (!canvas.value?.getContext('2d')) return
  renderer = boardRenderer(canvas.value)
  observer = new ResizeObserver(redraw)
  observer.observe(canvas.value)
  redraw()
})
onUnmounted(() => {
  observer?.disconnect()
  cancelAnimationFrame(frame)
})
function adjust(turn: number, tilt: number, step = 0, from = view) {
  view.turn = from.turn + turn
  view.tilt = Math.max(0.07, Math.min(1.29, from.tilt + tilt))
  view.zoom = Math.max(minZoom, Math.min(maxZoom, Math.round((from.zoom + step) * 10) / 10))
  redraw()
}
function reset() {
  Object.assign(view, initial)
  callout.value = false
  redraw()
}
function pick(index: number) {
  if (!pins.value[index]?.visible) reset()
  selected.value = index
  callout.value = true
}
function identify(e: PointerEvent) {
  const el = canvas.value!
  const r = el.getBoundingClientRect()
  return (
    renderer?.hit(
      ((e.clientX - r.left) * el.clientWidth) / r.width,
      ((e.clientY - r.top) * el.clientHeight) / r.height,
    ) ?? -2
  )
}
function down(e: PointerEvent, part = identify(e)) {
  if (!e.isPrimary || e.button !== 0) return
  callout.value = false
  if (part === -2) return // Swipe on the paper, rotate on the model.
  e.stopPropagation()
  // Pins can disappear behind a socket while the board is turning.
  canvas.value!.setPointerCapture(e.pointerId)
  drag = {
    x: e.clientX,
    y: e.clientY,
    id: e.pointerId,
    view: { ...view },
    moved: false,
    part,
    start: e.timeStamp,
  }
}
function move(e: PointerEvent) {
  if (!drag) {
    if (e.target === canvas.value && e.pointerType === 'mouse') hover.value = identify(e)
    return
  }
  if (e.pointerId !== drag.id) return
  const dx = e.clientX - drag.x,
    dy = e.clientY - drag.y
  if (!drag.moved && Math.hypot(dx, dy) < 5) return
  dragging.value = drag.moved = true
  hover.value = -1
  adjust(dx * 0.009, dy * 0.006, 0, drag.view)
}
function release(e: PointerEvent) {
  if (!drag || drag.id !== e.pointerId) return
  if (e.type === 'pointerup') {
    const dx = e.clientX - drag.x
    // A quick horizontal flick on a phone turns the page. Slow drags orbit.
    if (
      e.pointerType === 'touch' &&
      e.timeStamp - drag.start < 300 &&
      Math.abs(dx) > 72 &&
      Math.abs(dx) > Math.abs(e.clientY - drag.y) * 3
    ) {
      Object.assign(view, drag.view)
      redraw()
      emit('swipe', Math.sign(dx))
    } else if (!drag.moved && drag.part >= 0) pick(drag.part)
  }
  dragging.value = false
  if (drag.moved) redraw()
  drag = undefined
}
function key(e: KeyboardEvent) {
  const actions: Record<string, () => void> = {
    ArrowLeft: () => adjust(-0.16, 0),
    ArrowRight: () => adjust(0.16, 0),
    ArrowUp: () => adjust(0, -0.12),
    ArrowDown: () => adjust(0, 0.12),
    Home: reset,
    '+': () => adjust(0, 0, 0.1),
    '-': () => adjust(0, 0, -0.1),
  }
  if (Object.hasOwn(actions, e.key)) {
    e.preventDefault()
    actions[e.key]()
  }
}
</script>

<template>
  <div class="board-pane">
    <div
      class="drawing"
      @pointermove="move"
      @pointerleave="hover = -1"
      @pointerup="release"
      @pointercancel="release"
      @lostpointercapture="release"
      @keydown.esc="callout = false"
    >
      <div class="stamp"><i /> RK3588 <span>概念板</span></div>
      <canvas
        ref="canvas"
        :class="{ dragging, over: hover >= 0 }"
        tabindex="0"
        aria-label="RK3588 三维概念板，拖拽或用方向键旋转，Home 键复位，可用下方列表选择器件"
        @pointerdown="down"
        @keydown="key"
      />
      <template v-if="showPins">
        <button
          v-for="(p, i) in pins"
          v-show="p.visible"
          :key="i"
          type="button"
          class="pin"
          :class="{ hot: i === selected || hover === i }"
          :style="{ left: p.x + 'px', top: p.y + 'px' }"
          :aria-label="'选择 ' + parts[i].name"
          :aria-pressed="i === selected"
          @pointerdown="down($event, i)"
          @click="!$event.detail && pick(i)"
          @mouseenter="hover = i"
          @mouseleave="hover = -1"
        />
        <a
          v-if="callout && pins[selected]?.visible"
          class="callout"
          :href="withBase(parts[selected].href)"
          :style="{
            left: `clamp(58px, ${pins[selected].x}px, 100% - 58px)`,
            top: pins[selected].y + (pins[selected].y < 72 ? 34 : -34) + 'px',
          }"
          >{{ parts[selected].name }} ↗</a
        >
      </template>
      <div class="tools" @pointerdown.stop>
        <button
          type="button"
          aria-label="切换器件标记"
          title="切换器件标记"
          :aria-pressed="showPins"
          @click="showPins = !showPins"
        >
          <svg viewBox="0 0 24 24">
            <circle cx="12" cy="12" r="7" />
            <circle cx="12" cy="12" r="2" />
            <path d="M12 2v3m0 14v3M2 12h3m14 0h3" />
          </svg>
        </button>
        <button
          type="button"
          aria-label="放大"
          title="放大"
          :disabled="view.zoom >= maxZoom"
          @click="adjust(0, 0, 0.1)"
        >
          <svg viewBox="0 0 24 24"><path d="M5 12h14M12 5v14" /></svg>
        </button>
        <button
          type="button"
          aria-label="缩小"
          title="缩小"
          :disabled="view.zoom <= minZoom"
          @click="adjust(0, 0, -0.1)"
        >
          <svg viewBox="0 0 24 24"><path d="M5 12h14" /></svg>
        </button>
        <button type="button" aria-label="复位视角" title="复位视角" @click="reset">
          <svg viewBox="0 0 24 24"><path d="M4 10a8 8 0 1 1 1 7M4 4v6h6" /></svg>
        </button>
      </div>
      <div class="hint">
        <svg viewBox="0 0 24 24">
          <path d="M12 3v18m-9-9h18M9 6l3-3 3 3m-6 12 3 3 3-3M6 9l-3 3 3 3m12-6 3 3-3 3" /></svg
        >拖动旋转 · 点选器件
      </div>
      <span class="readout">{{ hover >= 0 ? parts[hover].name : '3D / 01' }}</span>
    </div>
    <div class="detail" aria-live="polite">
      <select v-model="selected" aria-label="选择板上器件" @pointerdown.stop @change="pick(selected)">
        <option v-for="(part, i) in parts" :key="part.name" :value="i">{{ part.name }}</option>
      </select>
      <a :href="withBase(parts[selected].href)">{{ parts[selected].title }}<span>↗</span></a>
    </div>
  </div>
</template>

<style scoped>
.board-pane {
  height: 100%;
  display: flex;
  flex-direction: column;
}
.drawing {
  position: relative;
  flex: 1;
  min-height: 0;
  overflow: hidden;
  background:
    radial-gradient(ellipse at center, transparent 33%, var(--paper) 99%),
    linear-gradient(90deg, var(--grid) 1px, transparent 1px),
    linear-gradient(var(--grid) 1px, transparent 1px);
  background-size:
    auto,
    22px 22px,
    22px 22px;
  background-position: center;
}
.tools button:disabled {
  opacity: 0.35;
  cursor: default;
}
canvas {
  position: absolute;
  inset: 0;
  width: 100%;
  height: 100%;
  touch-action: none;
  cursor: grab;
}
canvas.over {
  cursor: pointer;
}
canvas.dragging {
  cursor: grabbing;
}
.pin {
  position: absolute;
  width: 32px;
  height: 32px;
  transform: translate(-50%, -50%);
  display: grid;
  place-items: center;
  cursor: pointer;
  border-radius: 50%;
  touch-action: none;
}
.callout {
  position: absolute;
  transform: translate(-50%, -50%);
  background: #192823;
  color: white;
  border: 1px solid #fff9;
  border-radius: 5px;
  padding: 6px 10px;
  font: 600 12px/1.4 var(--vp-font-family-mono);
  white-space: nowrap;
  box-shadow: 0 4px 12px #0004;
}
.callout:hover {
  background: #a8361b;
}
.pin::before {
  content: '';
  width: 12px;
  height: 12px;
  border: 2px solid #fff;
  background: #ec562c;
  box-shadow:
    0 0 0 3px #14232366,
    0 2px 5px #0006;
  border-radius: 50%;
  transition: transform 0.16s;
}
.pin.hot::before,
.pin:focus-visible::before {
  transform: scale(1.23);
  box-shadow:
    0 0 0 4px #ff683e7a,
    0 0 0 5px #fff9,
    0 2px 5px #0006;
}
.stamp,
.hint,
.readout {
  position: absolute;
  pointer-events: none;
  color: var(--vp-c-text-2);
  display: flex;
  align-items: center;
  gap: 7px;
  font: 600 11px/1.4 var(--vp-font-family-mono);
}
.stamp {
  top: 16px;
  left: 18px;
  color: var(--vp-c-text-1);
  letter-spacing: 0.05em;
}
.stamp i {
  width: 7px;
  height: 7px;
  background: #4eaa7b;
  border-radius: 50%;
  box-shadow: 0 0 0 3px #4eaa7b20;
}
.stamp span,
.hint {
  font: 500 12px/1.4 var(--vp-font-family);
  letter-spacing: 0.03em;
}
.hint {
  bottom: 13px;
  left: 16px;
}
.readout {
  bottom: 14px;
  right: 16px;
  letter-spacing: 0.09em;
}
.tools {
  position: absolute;
  right: 12px;
  top: 10px;
  display: flex;
  background: var(--paper);
  border: 1px solid var(--vp-c-divider);
  border-radius: 6px;
}
.tools button {
  width: 32px;
  height: 30px;
  display: grid;
  place-items: center;
  color: var(--vp-c-text-2);
  cursor: pointer;
}
.tools button:hover,
.tools [aria-pressed='true'] {
  color: var(--vp-c-brand-1);
  background: var(--vp-c-brand-soft);
}
svg {
  width: 16px;
  height: 16px;
  stroke: currentColor;
  fill: none;
  stroke-width: 1.7;
  stroke-linecap: round;
  stroke-linejoin: round;
}
.detail {
  min-height: 58px;
  padding: 8px 17px;
  display: flex;
  align-items: center;
  justify-content: space-between;
  gap: 10px;
  border-top: 1px solid var(--vp-c-divider);
  background: var(--vp-c-bg-elv);
}
.detail select {
  color: var(--vp-c-text-1);
  background: var(--vp-c-bg-soft);
  font: 700 13px var(--vp-font-family-mono);
  cursor: pointer;
  padding: 7px 9px;
  border-radius: 4px;
  appearance: auto;
}
.detail a {
  display: flex;
  align-items: center;
  gap: 8px;
  font-size: 14px;
  font-weight: 600;
  text-align: right;
  line-height: 1.45;
  color: var(--vp-c-brand-1);
}
.detail a:hover {
  text-decoration: underline;
}
.detail a span {
  font-size: 18px;
}
@media (max-width: 600px) {
  .detail {
    padding: 8px 11px;
    gap: 6px;
  }
  .detail a {
    font-size: 12px;
    gap: 3px;
  }
  .detail select {
    font-size: 12px;
    padding: 7px 4px;
  }
  .tools {
    top: 7px;
    right: 7px;
  }
  .stamp {
    left: 12px;
    top: 15px;
  }
  .hint {
    left: 12px;
    bottom: 9px;
    font-size: 11px;
  }
  .readout {
    bottom: 9px;
  }
}
</style>
