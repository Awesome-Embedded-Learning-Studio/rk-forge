---
layout: home
hero:
  name: 'rk-<span>forge</span>'
  text: 从单片机到嵌入式 Linux
  tagline: 改过一点单片机 C 程序就能开始。点选板上的器件，看看 Linux 怎样使用它。手边没有开发板也能跟着练。
  actions:
    - theme: brand
      text: 第一课：对照两次开机
      link: /textbook/01-first-power-on/04-no-board-log-walkthrough
    - theme: alt
      text: 入门教材
      link: /textbook/
    - theme: alt
      text: 按开发板选课
      link: /tutorial/
features:
  - title: 写第一个 Linux 程序
    details: 用 C 读出电脑的开机时长，再把同一份代码编译成 ARM 程序，在模拟器里运行。
    link: /textbook/02-first-linux-program/
  - title: 从串口接收一帧数据
    details: 以前你让单片机发送数据，这次你来写 Linux 接收端。在电脑上用虚拟串口就能练习。
    link: /textbook/05-linux-applications/02-first-frame-from-serial
  - title: 看自己的程序随系统启动
    details: 在模拟器 QEMU 里启动两次 Linux。改过程序后，从启动记录里检查新版本有没有运行。
    link: /textbook/04-build-from-source/05-qemu-system-boot
  - title: RK3506B · 工业 Linux
    details: 从串口观察板子启动，再试试网口和其他外设。
    link: /tutorial/boot/
  - title: RK3568 · 驱动与外设
    details: 读懂 64 位系统的启动过程，查看屏幕和触摸控制器怎样接入 Linux。
    link: /tutorial/rk3568/
  - title: RK3588 · 显示与推理
    details: 了解开发板怎样显示 Ubuntu 桌面，再看应用怎样使用芯片上的神经网络加速器。
    link: /tutorial/rk3588/
---
