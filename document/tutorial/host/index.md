---
title: 环境准备
---

<PageHeader icon="🧰" title="环境准备" description="WSL2 + usbipd：在任何一块板开工之前，先有一个干净的开发环境" />

这一卷与板无关，三块板（RK3506B / RK3568 / RK3588）共用：rk-forge 的整条构建链跑在 Windows 上的 WSL2 里，串口看启动日志、烧录前的设备直通也都从 host 这边过。开工之前先把它走一遍，后面所有章节的 host 环境就不再是变量。

先装好 WSL 2 并配置网络和编辑器。需要连接开发板时，再用 usbipd-win 把 USB 设备转给 WSL。要构建 RK3506B 系统，可以跟着[构建指南](../boot/build.md)检查依赖。

<ChapterNav>
  <ChapterLink num="01" href="00_wsl2">想要真 Linux：WSL2 环境搭建</ChapterLink>
  <ChapterLink num="02" href="01_usbipd">usbipd-win：把 USB 设备直通进 WSL</ChapterLink>
</ChapterNav>
