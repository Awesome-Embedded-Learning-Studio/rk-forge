---
title: 引导启动
---

<PageHeader icon="🚀" title="引导启动" description="主线 U-Boot 2026.07-rc4 + 主线 Linux 7.1，从 rkbin 把 DDR 点亮一路跑到 shell" />

整条启动链最关键的事实，藏在 rkbin 那段闭源 blob 的前后分界上。rkbin 之前的那些环节，咱们借原厂 blob 把 DDR 点亮。rkbin 之后的环节（从 U-Boot 到 init），每一行的源码都能在主线仓库里翻到、能 `git bisect`、能打补丁。开源与闭源的分界线就画在 rkbin 之后。本卷要做的，就是把分界线之后的那段链路一条主线走到底：U-Boot 跑到 `=>` 提示符，内核认出咱们手写的板级设备树。再往后接 rootfs、跑到 `rk3506 login:` 的那一段，就归后面的几卷了。

> 本卷使用 Rockchip 提供的固件初始化内存。想了解这一步发生在何时，可以对照[启动记录](../../textbook/03-read-boot-log/01-power-on-to-login.md)。

准备自己编译系统时，可以按[RK3506B 构建指南](build.md)检查工具和生成镜像。

<ChapterNav>
  <ChapterLink num="01" href="00_roadmap">路线图：为什么是 RK3506，为什么 mainline-first</ChapterLink>
  <ChapterLink num="02" href="01_toolchain">工具链：arm-linux-gnueabihf</ChapterLink>
  <ChapterLink num="03" href="02_uboot_rkbin">U-Boot 与 rkbin：在闭源 blob 的咽喉上拔河</ChapterLink>
  <ChapterLink num="04" href="03_kernel">内核：补上那块属于咱们的板级设备树</ChapterLink>
</ChapterNav>
