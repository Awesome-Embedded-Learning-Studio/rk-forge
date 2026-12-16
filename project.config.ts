import { defineProject } from './site/.vitepress/config/schema'

export default defineProject({
  name: 'rk-forge',
  title: { 'zh-CN': 'rk-forge · 嵌入式 Linux' },
  description: { 'zh-CN': '从单片机 C 程序入门嵌入式 Linux，在电脑上练习应用编程和系统启动，再按 RK3506B、RK3568 或 RK3588 选课。' },
  base: '/rk-forge/',
  copyright: 'Copyright © 2026 Charliechen - 保留所有权利',

  documentsDir: 'document',
  siteDir: 'site',

  locales: [
    { code: 'zh-CN', label: '中文', default: true },
  ],

  nav: {
    'zh-CN': [
      { text: '首页', link: '/' },
      { text: '入门教材', link: '/textbook/' },
      { text: '板卡教程', link: '/tutorial/' },
      { text: '教材编写计划', link: '/todo/' },
      {
        text: '参考资料',
        items: [
          { text: '工程笔记', link: '/notes/' },
          { text: '固件与许可说明', link: '/notice/' },
        ],
      },
      { text: 'GitHub', link: 'https://github.com/Awesome-Embedded-Learning-Studio/rk-forge' },
    ],
  },

  sidebar: {
    volumes: [
      { name: 'todo', srcDir: 'todo', urlPrefix: '/todo' },
      { name: 'tutorial', srcDir: 'tutorial', urlPrefix: '/tutorial' },
      { name: 'textbook', srcDir: 'textbook', urlPrefix: '/textbook' },
      // 121 篇日更笔记平铺会撑爆侧栏:按编号每 20 篇收一段,当前段自动展开
      { name: 'notes', srcDir: 'notes', urlPrefix: '/notes', chunkFlatFiles: 20, chunkLabel: '笔记' },
    ],
  },

  github: {
    owner: 'Awesome-Embedded-Learning-Studio',
    repo: 'rk-forge',
    branch: 'main',
    documentsPath: 'document',
  },

  build: {
    concurrency: 4,
    rootPages: ['index.md'],
    rootAssets: [],
  },

  plugins: {
    cppTemplateEscape: true,
    kbd: true,
    math: false,
  },

  favicon: '/rk-forge/Awesome-Embedded.ico',

  homeBanner: {
    'zh-CN': '已经会在 Linux 下编译 C 程序？可以直接读 <a href="/rk-forge/textbook/05-linux-applications/">Linux 应用编程</a>，或选 <a href="/rk-forge/tutorial/">手里那块板的教程</a>。',
  },
})
