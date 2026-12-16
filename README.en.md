# rk-forge · Embedded Linux for microcontroller programmers

[中文](README.md) · [Read online](https://awesome-embedded-learning-studio.github.io/rk-forge/) · [Course index](document/textbook/index.md)

If you can edit a small C program for a microcontroller, you can start here. The lessons are in Chinese. The [first exercise](document/textbook/01-first-power-on/04-no-board-log-walkthrough.md) only needs a browser. Compare two serial logs, one from a successful boot and one from a stalled boot. Find the last step both systems reached.

## Work on your computer

[Write a C program that reports Linux uptime](document/textbook/02-first-linux-program/index.md). Run it locally, then compile it for ARM and run it under QEMU. On Windows, see the [WSL2 setup guide](document/tutorial/host/00_wsl2.md).

- For application development, [receive data over a virtual serial port and build a monitoring service](document/textbook/05-linux-applications/index.md).
- To study startup, [trace the boot log](document/textbook/03-read-boot-log/index.md), then [boot a system in QEMU](document/textbook/04-build-from-source/05-qemu-system-boot.md) and check which version of your program runs.

## Choose the board you have

rk-forge and imx-forge are independent starting points in the [Awesome-Embedded curriculum](https://awesome-embedded-learning-studio.github.io/Awesome-Embedded/roadmap/03-linux/rk-forge). You only need one board for the hardware labs.

| Board | Available lessons | Planned focus |
| --- | --- | --- |
| ATK RK3506B | [Boot](document/tutorial/boot/index.md) and [peripherals](document/tutorial/peripherals/index.md) | Industrial Linux and data acquisition |
| ATK RK3568 | [64-bit boot, display and touch](document/tutorial/rk3568/index.md) | Linux drivers and introductory Android apps |
| iTOP-RK3588 | [Desktop graphics](document/tutorial/rk3588/index.md) and [on-device inference](document/tutorial/rk3588/08_npu.md) | Edge AI and media acceleration |

## Reproduce a lab or contribute

See the [RK3506B build guide](document/tutorial/boot/build.md), [root filesystem inputs](rootfs/) and [QEMU setup](src/sim/README.md). To [report a problem](https://github.com/Awesome-Embedded-Learning-Studio/rk-forge/issues), include the lesson, command and actual output. See the [contribution guide](.github/CONTRIBUTING.md) for changes to lessons or code.

[MIT license](LICENSE). Patches derived from GPL projects retain their original licenses. Rockchip's proprietary `rkbin` firmware is referenced as a Git submodule and is not redistributed here.
