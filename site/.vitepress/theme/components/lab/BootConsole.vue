<script setup lang="ts">
import { computed, nextTick, onMounted, onUnmounted, ref } from 'vue'
import { withBase } from 'vitepress'

const stages = [
  {
    name: '引导',
    lines: [
      'DDR   LPDDR4X  16 GiB',
      'U-Boot SPL 2026.10',
      'Trying to boot from MMC2',
      'U-Boot 2026.10  ·  RK3588',
      'Loading kernel and device tree ... OK',
    ],
  },
  {
    name: '内核',
    lines: [
      'Starting kernel ...',
      '[    0.000000] Linux version 7.1.0',
      '[    0.012814] Machine: RK-Forge RK3588',
      '[    0.138166] SMP: 8 CPUs online',
      '[    1.372409] mmcblk0: p1 p2 p3',
    ],
  },
  {
    name: '根文件系统',
    lines: [
      '[    1.622825] EXT4-fs: mounted /dev/mmcblk0p3',
      '[    1.698221] Run /sbin/init as init process',
      '[  OK  ] Started serial console.',
    ],
  },
  { name: '终端', lines: ['Welcome to rk-forge  ·  aarch64', '输入 help 查看模拟命令。'] },
]
const boot = stages.flatMap((s, index) => s.lines.map((text) => ({ text, index })))
const count = ref(0)
const ready = computed(() => count.value === boot.length)
const phase = computed(() => boot[Math.max(count.value - 1, 0)].index)
const log = ref<HTMLDivElement>()
const command = ref('')
const history = ref<string[]>([])
const cleared = ref(false)
let timer: number | undefined
let start = 0
function scroll() {
  nextTick(() => {
    if (log.value) log.value.scrollTop = log.value.scrollHeight
  })
}
function finish() {
  window.clearTimeout(timer)
  count.value = boot.length
  scroll()
}
function reboot() {
  window.clearTimeout(timer)
  count.value = 0
  command.value = ''
  history.value = []
  cleared.value = false
  start = Date.now()
  if (matchMedia('(prefers-reduced-motion: reduce)').matches) return finish()
  function tick() {
    count.value++
    scroll()
    if (!ready.value) timer = window.setTimeout(tick, count.value === 5 ? 600 : 210)
  }
  tick()
}
function run(value: string) {
  const cmd = value.trim().replace(/\s+/g, ' ')
  command.value = ''
  if (!cmd) return
  if (cmd === 'reboot') return reboot()
  if (cmd === 'clear') {
    history.value = []
    cleared.value = true
    return
  }
  const uptime = ((Date.now() - start) / 1000).toFixed(2)
  const responses = new Map([
    ['help', 'uname -a   cat /proc/uptime   ls   pwd   dmesg   clear   reboot'],
    ['uname', 'Linux'],
    ['uname -a', 'Linux rk-forge 7.1.0 #1 SMP aarch64 GNU/Linux'],
    ['uname -m', 'aarch64'],
    ['pwd', '/root'],
    ['ls', 'examples  welcome.txt'],
    ['cat /proc/uptime', `${uptime}  ${(Number(uptime) * 7.39).toFixed(2)}`],
    [
      'dmesg',
      boot
        .filter((l) => l.text.startsWith('[    '))
        .map((l) => l.text)
        .join('\n'),
    ],
  ])
  history.value = [
    ...history.value,
    `~ # ${cmd}`,
    responses.get(cmd) ?? '未模拟这条命令，输入 help 查看可用命令。',
  ].slice(-60)
  scroll()
}
onMounted(reboot)
onUnmounted(() => window.clearTimeout(timer))
</script>

<template>
  <div class="terminal">
    <div class="serial"><span>● &nbsp;UART / 模拟输出</span><b>1500000 · 8N1</b></div>
    <div class="phases">
      <span v-for="(item, i) in stages" :key="item.name" :class="{ on: i <= phase }">{{ item.name }}</span>
    </div>
    <div ref="log" class="log" tabindex="0" aria-label="模拟串口输出">
      <template v-if="!cleared">
        <div
          v-for="(line, i) in boot.slice(0, count)"
          :key="i"
          :class="{ ok: line.text.includes('OK') || line.index === 3 }"
        >
          {{ line.text }}
        </div>
      </template>
      <div v-for="(line, i) in history" :key="i" :class="{ ok: line.startsWith('~ #') }">{{ line }}</div>
      <span v-if="!ready" class="cursor">▍</span>
    </div>
    <form v-if="ready" @submit.prevent="run(command)" @pointerdown.stop>
      <label
        >~ #
        <input
          v-model="command"
          aria-label="输入模拟命令"
          placeholder="help"
          spellcheck="false"
          autocapitalize="off"
          autocomplete="off"
          maxlength="90"
      /></label>
      <button type="submit">执行 ↵</button>
    </form>
    <footer>
      <button v-if="!ready" @click="finish">跳到命令行</button>
      <template v-else>
        <button @click="reboot">重新开机</button>
        <button @click="run('cat /proc/uptime')">查看开机时长</button>
      </template>
      <a :href="withBase('/textbook/03-read-boot-log/01-power-on-to-login')">读懂启动记录 ↗</a>
    </footer>
  </div>
</template>

<style scoped>
.terminal {
  height: 100%;
  display: flex;
  flex-direction: column;
  color: #dfebdd;
  background: #15221f;
  font: 12px/1.65 var(--vp-font-family-mono);
}
.serial,
.phases,
form,
footer {
  display: flex;
  align-items: center;
  gap: 12px;
  padding: 0 18px;
}
.serial {
  padding-top: 13px;
  color: #93e3b3;
  letter-spacing: 0.05em;
  justify-content: space-between;
}
.serial b {
  color: #aec1b9;
  font-weight: 400;
  font-size: 11px;
}
.phases {
  gap: 5px;
  margin: 11px 0;
}
.phases span {
  flex: 1;
  border-top: 2px solid #41514b;
  color: #98ada6;
  padding-top: 5px;
  font-size: 11px;
  white-space: nowrap;
}
.phases .on {
  color: #ffc088;
  border-color: #f68a57;
}
.log {
  flex: 1;
  padding: 0 18px 8px;
  overflow: auto;
  white-space: pre-wrap;
  overflow-wrap: anywhere;
  user-select: text;
  scrollbar-color: #5a7369 transparent;
}
.ok,
.cursor,
label {
  color: #a0e9b6;
}
form {
  border-top: 1px solid #344740;
  padding-block: 6px;
  color: #ffb180;
}
label {
  display: flex;
  align-items: center;
  flex: 1;
  gap: 6px;
  min-width: 0;
}
input {
  flex: 1;
  min-width: 0;
  background: transparent;
  color: #fff;
  font: inherit;
  outline: none;
  caret-color: #a0e9b6;
}
footer {
  min-height: 52px;
  border-top: 1px solid #344740;
  gap: 7px;
  font: 500 12px var(--vp-font-family);
}
footer a {
  margin-left: auto;
  color: #ffc394;
  white-space: nowrap;
}
button {
  cursor: pointer;
  color: inherit;
  border: 1px solid #526b60;
  padding: 5px 9px;
  border-radius: 4px;
}
button:hover {
  background: #30463e;
}
@media (max-width: 520px) {
  .serial,
  .phases,
  form,
  footer,
  .log {
    padding-inline: 10px;
  }
  footer {
    font-size: 11px;
    gap: 4px;
  }
  button {
    padding: 5px;
  }
  input {
    font-size: 16px;
  }
  .log {
    font-size: 11px;
  }
}
</style>
