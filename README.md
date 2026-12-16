# rk-forge · 从单片机到嵌入式 Linux

[在线阅读](https://awesome-embedded-learning-studio.github.io/rk-forge/) · [教材目录](document/textbook/index.md) · [English](README.en.md)

如果你改过一点单片机的 C 程序，会用变量、条件和循环，就可以从这里学 Linux。第一课只需要浏览器，不用买板，也不用先编译系统。

**[打开第一课：对照两次开机的串口记录](document/textbook/01-first-power-on/04-no-board-log-walkthrough.md)**。一次开机成功，另一次中途停了。试着找出两次开机最后都走到的那一行，再看看是哪条命令查出了系统已经运行了多久。

## 在电脑上动手

接着写[第一个 Linux 程序](document/textbook/02-first-linux-program/index.md)，用 C 读出开机时长。先在电脑上编译运行，再把同一份代码编译成 ARM 程序，用模拟器 QEMU 运行。用 Windows 的读者可以跟着[环境准备](document/tutorial/host/00_wsl2.md)装好 Linux。

之后看你更想做什么：

- **想写应用**，就把小程序改成[采集服务](document/textbook/05-linux-applications/index.md)。以前你让单片机往串口发数据，这次你写接收端，用虚拟串口练习收齐一帧数据。
- **想弄清系统怎么启动**，就从[启动记录](document/textbook/03-read-boot-log/index.md)里找出 Linux 接手的位置，再[用 QEMU 启动系统](document/textbook/04-build-from-source/05-qemu-system-boot.md)。改一次程序，重启后看打印的版本有没有变。

## 手里有开发板，选对应的教程

在 [Awesome-Embedded 的嵌入式 Linux 路线](https://awesome-embedded-learning-studio.github.io/Awesome-Embedded/roadmap/03-linux/rk-forge)里，rk-forge 和 imx-forge 是并列的入口。基础知识在这里就能学，三块 Rockchip 开发板任选一块即可。

| 开发板 | 现有教程 | 后续方向 |
| --- | --- | --- |
| 正点原子 RK3506B | [从上电到内核启动](document/tutorial/boot/index.md)，再试[网口和串口](document/tutorial/peripherals/index.md) | 工业 Linux 与数据采集 |
| 正点原子 RK3568 | [看 64 位 Linux 启动，查屏幕和触摸的配置](document/tutorial/rk3568/index.md) | Linux 驱动开发与 Android 应用入门 |
| 迅为 iTOP-RK3588 | [从系统启动到桌面显示](document/tutorial/rk3588/index.md)，再看[板端推理实验](document/tutorial/rk3588/08_npu.md) | 端侧 AI 与音视频加速 |

## 复现实验和参与编写

想自己编译系统，可以从 [RK3506B 构建指南](document/tutorial/boot/build.md)开始。[板级配置和补丁](boards/)描述硬件，[根文件系统](rootfs/)提供各板运行的程序和配置。用 [forge](src/forge/) 构建镜像，或按[仿真说明](src/sim/README.md)在电脑上做实验。

如果某一步跟不下去，欢迎[告诉我们](https://github.com/Awesome-Embedded-Learning-Studio/rk-forge/issues)你读的是哪一节、执行了什么命令，以及实际看到了什么。补充实验或修改代码前请看[贡献指南](.github/CONTRIBUTING.md)。

本仓库采用 [MIT 许可证](LICENSE)。源自 GPL 项目的补丁保留原许可。Rockchip 的专有固件 `rkbin` 通过 Git 子模块引用，不随本仓库再分发。
