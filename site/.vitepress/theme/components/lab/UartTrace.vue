<script setup lang="ts">
import { computed, ref } from 'vue'
import { withBase } from 'vitepress'

const byte = ref(82)
const bits = computed(() => [0, ...Array.from({ length: 8 }, (_, i) => (byte.value >> i) & 1), 1])
const ascii = computed(() =>
  byte.value === 32
    ? '空格'
    : byte.value < 32 || byte.value > 126
      ? '不可打印'
      : String.fromCharCode(byte.value),
)
const trace = computed(
  () => 'M0 34 H30 ' + bits.value.map((v, i) => `V${v ? 34 : 132} H${90 + i * 60}`).join(' ') + ' H660',
)
</script>

<template>
  <div class="wave">
    <div class="info">
      <span>UART TX &nbsp; / &nbsp; 8N1</span
      ><b>0x{{ byte.toString(16).padStart(2, '0').toUpperCase() }} &nbsp; {{ ascii }}</b>
    </div>
    <div class="scope">
      <svg viewBox="0 0 660 168" role="img" :aria-label="'从低位开始发送：' + bits.slice(1, 9).join(' ')">
        <path
          v-for="i in 11"
          :key="i"
          :d="`M${i * 60 - 30} 0v168`"
          stroke="currentColor"
          stroke-dasharray="4 5"
          opacity=".25"
        />
        <path :d="trace" stroke="var(--vp-c-brand-1)" fill="none" stroke-width="4" stroke-linejoin="round" />
        <circle
          v-for="(v, i) in bits"
          :key="i"
          :cx="60 + i * 60"
          :cy="v ? 34 : 132"
          r="5"
          fill="var(--vp-c-brand-1)"
        />
      </svg>
      <div class="bits">
        <span>起始</span
        ><button
          v-for="i in 8"
          :key="i"
          :aria-label="`切换第 ${i - 1} 位`"
          :aria-pressed="!!bits[i]"
          @click="byte ^= 1 << (i - 1)"
        >
          {{ bits[i] }}</button
        ><span>停止</span>
      </div>
    </div>
    <p>试着改一位，看串口发出的字符怎么变。数据从最低位开始发送。</p>
    <footer>
      <button v-for="c in 'RK358'" :key="c" @click="byte = c.charCodeAt(0)">{{ c }}</button
      ><a :href="withBase('/textbook/05-linux-applications/02-first-frame-from-serial')"
        >动手接收串口数据 ↗</a
      >
    </footer>
  </div>
</template>

<style scoped>
.wave {
  height: 100%;
  display: flex;
  flex-direction: column;
  color: var(--vp-c-text-2);
}
.info,
footer {
  display: flex;
  align-items: center;
  padding: 0 17px;
  gap: 6px;
  min-height: 54px;
}
.info {
  justify-content: space-between;
  font: 600 12px var(--vp-font-family-mono);
}
b {
  font-size: 18px;
  color: var(--vp-c-text-1);
}
.scope {
  margin: auto 10px;
}
svg {
  display: block;
  width: 100%;
  background: repeating-linear-gradient(
    0deg,
    transparent,
    transparent 19px,
    var(--grid) 19px,
    var(--grid) 20px
  );
}
.bits {
  margin: 5px 4.545%;
  display: grid;
  grid-template-columns: repeat(10, 1fr);
  align-items: center;
  justify-items: center;
  font-size: 11px;
}
button {
  width: clamp(23px, 4vw, 33px);
  height: 31px;
  border: 1px solid var(--vp-c-divider);
  background: var(--vp-c-bg-elv);
  color: var(--vp-c-text-1);
  font: 600 14px var(--vp-font-family-mono);
  border-radius: 4px;
  cursor: pointer;
}
button:hover,
button[aria-pressed='true'] {
  color: var(--vp-c-brand-1);
  background: var(--vp-c-brand-soft);
  border-color: currentColor;
}
p {
  font-size: 13px;
  padding: 12px 18px;
  line-height: 1.6;
}
footer {
  border-top: 1px solid var(--vp-c-divider);
  background: var(--vp-c-bg-elv);
}
a {
  margin-left: auto;
  color: var(--vp-c-brand-1);
  font-size: 13px;
  font-weight: 600;
}
@media (max-width: 500px) {
  footer,
  .info {
    padding: 0 10px;
  }
  .bits {
    font-size: 10px;
  }
  .scope {
    margin-inline: 2px;
  }
  p,
  a {
    font-size: 12px;
  }
}
</style>
