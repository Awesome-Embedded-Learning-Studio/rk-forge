---
title: RK3568 教程
---

# 正点原子 ATK-DLRK3568

从串口出现的第一段启动信息读到 `login:`，再看 Linux 怎样识别屏幕和触摸控制器。如果还不熟悉设备树（描述板上硬件和接线的文件），可以先读[Linux 怎么知道板子上接了什么](../../textbook/03-read-boot-log/02-how-linux-knows-hardware.md)。

> 下面的实验记录来自开发板。部分板级设备树和屏幕配置当时只改在本地，重新下载仓库不一定能复现相同的外设表现。具体差异见[外设一章](02_peripherals.md)。

<ChapterNav>
  <ChapterLink num="00" href="00_roadmap">开发板与实验范围</ChapterLink>
  <ChapterLink num="01" href="01_boot">引导启动：主线 7.1 板上首启到 login</ChapterLink>
  <ChapterLink num="02" href="02_peripherals">板级 DT 八子系统：从"能启动"到"能用"</ChapterLink>
</ChapterNav>

> 本次实验只确认了无线网卡驱动能参与编译，尚未在板上验证无线联网。
