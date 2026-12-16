import { createContentLoader, createMarkdownRenderer } from 'vitepress'
import project from '../../../../project.config'

// 二级标题分篇，三级标题分章。用站点的 Markdown 渲染器处理行内代码和链接，
// 教程留在站内，日志与补丁按仓库配置转到 GitHub。
const source = 'todo/rk-forge-教程目录.md'

function routeOf(text: string) {
  if (text.startsWith('RK3568 Android')) return 'android'
  if (text.startsWith('RK3568')) return 'rk3568'
  if (text.startsWith('RK3506B')) return 'rk3506b'
  if (text.startsWith('RK3588')) return 'rk3588'
  if (/^(暂时无板|无板实验)/.test(text)) return 'sim'
  if (text === '随用随查') return 'reference'
  return 'linux'
}

function parseCatalog(markdown: string, inline: (text: string) => string) {
  const [preamble, ...parts] = markdown.replace(/\r\n/g, '\n').split(/^## /m)
  const intro = preamble.match(/^> (.+)$/m)?.[1]
  const sections = parts.filter(part => part.includes('\n### ')).map((part, i) => {
    const [header, ...chapters] = part.trim().split(/^### /m)
    const [title, todo] = header.trim().split(/\n\s*\n/)
    const route = routeOf(title)
    const group = route === 'reference' ? '查阅' : route !== 'linux' ? '选一块板做项目'
      : ['第一次上电', '第一个 Linux 程序'].includes(title) ? '新手从这里开始' : '继续学 Linux'

    const entries = chapters.map((chapter, j) => {
      const [heading, ...lines] = chapter.trim().split(/\n+/)
      const split = heading.indexOf(' · ')
      const label = split < 0 ? '附录' : heading.slice(0, split)
      const title = split < 0 ? heading : heading.slice(split + 3)
      const lessons: { html: string, done: boolean | null }[] = []
      const notes: { type: string, html: string, route?: string }[] = []

      for (const line of lines) {
        const task = line.match(/^- \[([ xX])\] (.+)$/)
        const item = line.match(/^\d+\. (.+)$/)
        const ref = line.match(/^- \*\*(.+?)\*\*：/)
        const field = line.match(/^\*\*(器材|进展|教材)\*\*：/)
        if (task) lessons.push({ html: inline(task[2]), done: task[1] !== ' ' })
        else if (item) lessons.push({ html: inline(item[1]), done: null })
        else if (ref) notes.push({ type: '参考', route: routeOf(ref[1]), html: inline(line.slice(2)) })
        else if (field) notes.push({ type: field[1], html: inline(line) })
        else if (/^(动手检查|使用方式)：/.test(line)) {
          notes.push({ type: '检查', html: inline(line.replace(/^(.+?)：/, '**$1**　')) })
        } else notes.push({ type: '说明', html: inline(line) })
      }

      if (route !== 'reference' && !lessons.some(l => l.done !== null)) {
        throw new Error(`${source}：${heading} 缺少 Markdown 小节清单`)
      }
      return {
        id: `${i}-${j}`, title, label, lessons, notes,
        route: route === 'linux' ? routeOf(label) : route,
        kind: notes.some(n => n.type === '器材') ? label : ''
      }
    })
    return { id: `part${i + 1}`, number: String(i + 1).padStart(2, '0'), title, group, todo: inline(todo || ''), entries }
  })
  if (!sections.length) throw new Error(`${source}：没有找到篇目`)
  return { intro, sections }
}

export declare const data: ReturnType<typeof parseCatalog>

export default createContentLoader(source, {
  includeSrc: true,
  async transform([page]) {
    if (!page?.src) throw new Error(`找不到 ${source}`)
    const md = await createMarkdownRenderer(project.documentsDir)
    return parseCatalog(page.src, text => md.renderInline(text, { relativePath: source, cleanUrls: true }))
  }
})
