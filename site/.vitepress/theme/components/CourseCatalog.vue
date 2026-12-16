<script setup lang="ts">
import { computed, onMounted, onUnmounted, ref, watch } from 'vue'
import { withBase } from 'vitepress'
import { data } from './catalog.data'

const routes = {
  all: ['全部目录', '选手里的板，看看自己可以怎样学。展开章名查看小节和实验，文末列出了现有材料和还需验证的内容。'],
  rk3506b: ['RK3506B', '可以从 DS1 心跳灯开始，再接单片机收数据。做采集终端就补串口和服务，做网关就接着学双网口和存储恢复。'],
  rk3568: ['RK3568 Linux', '先看一颗灯和四个按键，再写练习模块，用 AP3216C 练习驱动，最后自己试试 SH3001。屏幕、硬盘和摄像头都可以跳过。'],
  android: ['RK3568 Android', '在模拟器里写一个能显示设备状态的小应用，确认适配镜像后再装到板上。不要求先学 Linux 驱动。'],
  rk3588: ['RK3588', '从一张图片开始，图像分类和视频处理任选一条。入门不用买摄像头，想先玩外设的话请核对底板版本。'],
  sim: ['暂时无板', '先读启动记录，在电脑上用虚拟串口练习。准备好构建产物后，选一个 QEMU 简化模型。真实存储和外设留到有板时再验证。']
}
const route = ref<keyof typeof routes>('all')
const query = ref('')
const labs = ref(false)
const kind = ref('')
const entries = data.sections.flatMap(s => s.entries)
const tasks = entries.flatMap(e => e.lessons).filter(l => l.done !== null)
const written = tasks.filter(t => t.done).length

function matchesRoute(r?: string) {
  return !r || route.value === 'all' || r === route.value || r === 'reference'
    || (r === 'linux' && route.value !== 'android')
}

function inRoute(e: typeof entries[number]) {
  if (labs.value && route.value === 'sim') return e.kind === '记录排查'
  return matchesRoute(e.route)
}

const kinds = computed(() => [...new Set(entries.filter(inRoute).map(e => e.kind).filter(Boolean))])
function pick(key: keyof typeof routes) {
  route.value = key
  if (key === 'android') labs.value = false
  if (!kinds.value.includes(kind.value)) kind.value = ''
  query.value = ''
}

function reset() {
  labs.value = false
  kind.value = ''
  pick('all')
}

function normalize(text: string) {
  return text.normalize('NFKC').toLowerCase().replace(/<[^>]+>|\s/g, '')
}

const sections = computed(() => {
  const search = normalize(query.value)
  return data.sections.map(section => ({
    ...section,
    entries: section.entries.filter(inRoute)
      .filter(e => !labs.value || (e.kind && (!kind.value || e.kind === kind.value)))
      .map(e => ({ ...e, notes: e.notes.filter(n => matchesRoute(n.route)) }))
      .filter(e => !search || normalize([
        section.title, e.label, e.title, ...e.lessons.map(l => l.html), ...e.notes.map(n => n.html)
      ].join(' ')).includes(search))
  })).filter(s => s.entries.length)
})
const visible = computed(() => sections.value.flatMap(s => s.entries))
const opened = ref(new Set<string>())
function expand(all: boolean) {
  opened.value = new Set(all ? visible.value.map(e => e.id) : [])
}
function toggle(id: string) {
  if (!opened.value.delete(id)) opened.value.add(id)
}
watch(visible, list => {
  expand(!!query.value.trim())
  if (list.length) opened.value.add(list[0].id)
}, { immediate: true })

const active = ref('')
function highlight() {
  let current = sections.value[0]?.id
  const atBottom = window.scrollY > 0 && window.innerHeight + window.scrollY >= document.documentElement.scrollHeight - 1
  for (const section of sections.value) {
    const node = document.getElementById(section.id)
    if (!node || (!atBottom && node.getBoundingClientRect().top > 120)) break
    current = section.id
  }
  active.value = current
}
function jump(event: Event) {
  const select = event.target as HTMLSelectElement
  document.getElementById(select.value)?.scrollIntoView()
  select.value = ''
}
function printRoute() { window.print() }
const printing = ref(false)
function beforePrint() { printing.value = true }
function afterPrint() { printing.value = false }
onMounted(() => {
  highlight()
  window.addEventListener('scroll', highlight, { passive: true })
  window.addEventListener('beforeprint', beforePrint)
  window.addEventListener('afterprint', afterPrint)
})
watch(sections, highlight, { flush: 'post' })
onUnmounted(() => {
  window.removeEventListener('scroll', highlight)
  window.removeEventListener('beforeprint', beforePrint)
  window.removeEventListener('afterprint', afterPrint)
})
</script>

<template>
  <div id="catalog" class="catalog">
    <header>
      <div class="wrap">
        <div class="row mast">
          <span class="brand">ROCKCHIP · 嵌入式 Linux</span>
          <span>新教材 · 目录讨论稿</span>
        </div>
        <h1><span>rk-forge</span>教程目录</h1>
        <p>{{ data.intro }}</p>
      </div>
    </header>

    <div class="wrap">
      <div class="row filters">
        <div class="row" role="group" aria-label="按学习路线筛选">
          <button v-for="([name], key) in routes" :key="key" class="profile"
            :aria-pressed="route === key" @click="pick(key)">{{ name }}</button>
        </div>
        <input v-model="query" type="search" aria-label="搜索当前路线的标题和内容" placeholder="在当前路线搜课，如串口">
      </div>
      <div v-if="route !== 'android'" class="row labbar">
        <label><input v-model="labs" type="checkbox" @change="kind = ''">只看外设实验</label>
        <select v-if="labs && route !== 'sim'" v-model="kind" aria-label="按器材和学习方式筛选">
          <option value="">全部实验</option>
          <option v-for="k in kinds" :key="k">{{ k }}</option>
        </select>
        <small>{{ labs ? '按硬件条件分类，主线系统能否运行请看每章进展。' : '可按器材选课，也可以搜索芯片型号、总线或厂商章节。' }}</small>
      </div>
      <p class="hint">{{ labs && route === 'sim' ? '只列出能从已有记录开始的排查课。读日志不能代替实际接线与测量。' : routes[route][1] }}</p>

      <div class="columns">
        <aside>
          <nav aria-label="篇目">
            <template v-for="(s, i) in sections" :key="s.id">
              <p v-if="s.group !== sections[i-1]?.group" class="group">{{ s.group }}</p>
              <a :href="`#${s.id}`" :aria-current="s.id === active ? 'location' : undefined">{{ s.title }}</a>
            </template>
          </nav>
          <a class="back" href="#catalog">回到顶部选板 ↑</a>
        </aside>
        <article>
          <select class="mobile" aria-label="跳到所选篇目" @change="jump">
            <option value="">跳至篇目…</option>
            <option v-for="s in sections" :key="s.id" :value="s.id">{{ s.title }}</option>
          </select>
          <div class="row tools">
            <span aria-live="polite">{{ sections.length }} 篇 · {{ visible.length }} 项{{ labs ? '驱动与外设实验' : '目录' }}</span>
            <div class="row actions">
              <button @click="expand(true)">展开全部</button>
              <button @click="expand(false)">收起全部</button>
              <button @click="printRoute">打印本路线</button>
            </div>
          </div>
          <div class="row progress">
            <a :href="withBase('/todo/001-textbook-outline')">教材总纲</a>
            <a :href="withBase('/todo/boards')">板卡课纲</a>
            <a :href="withBase('/todo/rk-forge-教程目录')">全书编写进度 {{ written }} / {{ tasks.length }} 小节</a>
          </div>
          <p v-if="!visible.length" class="empty">
            这条路线里没找到匹配的章节。
            <button @click="reset">清除筛选</button>
          </p>
          <section v-for="s in sections" :id="s.id" :key="s.id">
            <div class="row section-head">
              <h2><span v-if="!labs">{{ s.number }}</span>{{ s.title }}</h2>
              <span class="todo-link" v-html="s.todo" />
            </div>
            <details v-for="e in s.entries" :key="e.id" :open="printing || opened.has(e.id)">
              <summary @click.prevent="toggle(e.id)">
                <span class="label" :data-label="e.label">{{ e.label }}</span>
                <span class="title">{{ e.title }}</span>
              </summary>
              <div class="inside">
                <template v-for="note in e.notes">
                  <p v-if="note.type === '器材'" class="gear" v-html="note.html" />
                </template>
                <ol v-if="e.lessons.length">
                  <li v-for="(lesson, j) in e.lessons" :key="j">
                    <span class="number" :class="{ done: lesson.done }">{{ lesson.done ? '已写' : String(j + 1).padStart(2, '0') }}</span>
                    <span v-html="lesson.html" />
                  </li>
                </ol>
                <template v-for="note in e.notes">
                  <p v-if="note.type !== '器材'" :data-note="note.type" v-html="note.html" />
                </template>
              </div>
            </details>
          </section>
          <footer><a href="#catalog">回到顶部 ↑</a>rk-forge　/　课程以实际发布为准。</footer>
        </article>
      </div>
    </div>
  </div>
</template>

<style>
/* 目录与待办沿用同一个文档布局，避免切换时卸载仍在处理滚动的右侧大纲。
   仅此页使用自己的宽版目录和篇目导航。 */
.Layout.course-catalog-page .VPDoc.has-aside,
.Layout.course-catalog-page .VPDoc.has-aside > .container,
.Layout.course-catalog-page .VPDoc.has-aside > .container > .content,
.Layout.course-catalog-page .VPDoc.has-aside .content-container {
  max-width: none;
  padding: 0;
}
.Layout.course-catalog-page .VPDoc .aside,
.Layout.course-catalog-page .VPDocFooter,
.Layout.course-catalog-page .VPLocalNav { display: none; }
@media print {
  .course-catalog-page .VPNav, .course-catalog-page .VPFooter { display: none; }
}
</style>

<style scoped src="./course-catalog.css"></style>
