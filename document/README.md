# rk-forge 学习目录

第一次接触 Linux？打开[两次开机的串口记录](textbook/01-first-power-on/04-no-board-log-walkthrough.md)，找到两次启动开始出现差异的位置。接下来按[入门教材](textbook/index.md)在电脑上做实验。

## 按需要找资料

- 想自己写程序，从[读取开机时长](textbook/02-first-linux-program/index.md)开始，再练习[串口接收和采集服务](textbook/05-linux-applications/index.md)。
- 想了解启动过程，跟着[启动记录](textbook/03-read-boot-log/index.md)读到登录提示，再[用 QEMU 启动系统](textbook/04-build-from-source/05-qemu-system-boot.md)。
- 有开发板就选对应的实验：[RK3506B](tutorial/boot/index.md)、[RK3568](tutorial/rk3568/index.md) 或 [RK3588](tutorial/rk3588/index.md)。[板卡教程目录](tutorial/index.md)还收录了开发环境和系统构建的章节。
- 实验结果和书里不同，可以查[工程笔记](notes/index.md)。教材引用的早期串口记录链接到当时的仓库版本，便于逐行核对。
- 准备构建 RK3506B 系统时，请看[构建指南](tutorial/boot/build.md)和[固件说明](notice/blobs.md)。

## 参与编写

[教材编写计划](todo/index.md)列出待写章节和实验要求。可以从[板卡课纲](todo/boards.md)查每块板的选题和进展。提交改动前请看[贡献指南](../.github/CONTRIBUTING.md)。
