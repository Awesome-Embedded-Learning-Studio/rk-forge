---
title: 暂时无板 · 用 QEMU 观察系统启动
---

# 暂时无板 · 用 QEMU 观察系统启动

> [第二篇](../02-first-linux-program/03-cross-compile-and-qemu.md)里，咱们在电脑上运行 ARM 版的开机时长程序，读到的还是电脑里那套 Linux 的时间。这次电脑开着不动，咱们让程序连续两回读到不到一秒的开机时长。
>
> 您会在终端里看到两次 U-Boot 提示符。第一次启动的程序打印 `v1`，第二次打印 `v2`。具体过了几秒跟电脑速度有关，咱们要核对的是两次输出的版本。

[篇目录](index.md) · [入门教材](../index.md)

## 哪个内核回答了程序的问题？

咱们用 `qemu-aarch64-static` 运行一个 ARM 程序时，QEMU 翻译指令，把读文件之类的请求交给电脑里的 Linux 内核。换成 `qemu-system-aarch64`，QEMU 还提供内存和串口等设备，里面能跑另一份 Linux 内核。这次咱们让这份内核自己提供 `/proc/uptime`。

这节课用仓库里的 `rk3568-lite` 简化模型。咱们从 U-Boot 开始，跳过芯片上电时的片内启动代码、内存初始化和早期加载程序。整个实验只在电脑上生成文件，不向任何存储设备烧录。

## 让 QEMU 认识 rk3568-lite

咱们从仓库根目录开始，用 Bash 执行下面的命令。请准备几个空目录，已有同名源码树的读者可以另取一份干净的仓库练习。除了 Git、Python 3 和本机 C/C++ 编译器，还需要 Make、Meson 和 Ninja（后两者负责配置和执行 QEMU 的构建），以及 GLib、Pixman 的开发文件。编内核和 U-Boot 还用到 `bc`、`flex`、`bison`、OpenSSL 开发文件和设备树编译器 `dtc`。ARM64 工具链要带静态 C 运行库，装法见[交叉编译课](../02-first-linux-program/03-cross-compile-and-qemu.md)。

```sh
export RK=$PWD
git clone --depth 1 --branch v11.1.0 https://github.com/qemu/qemu third_party/qemu
cd third_party/qemu
git apply "$RK/src/sim/qemu-sim-machines.patch"
mkdir build
cd build
../configure --target-list=aarch64-softmmu
ninja -j8
cd "$RK"
third_party/qemu/build/qemu-system-aarch64 -M help | grep rk35
```

咱们只编 ARM64 系统模拟器。`-M help` 列的是这个程序认识的机器，笔者在输出里找到了这两行：

```text
rk3568-lite          Rockchip RK3568 minimal (mainline Linux bring-up)
rk3588-lite          Rockchip RK3588 minimal heterogeneous (mainline Linux bring-up)
```

如果您只看到普通的 `virt` 机器而找不到这两行，查一下运行的是哪个 QEMU。发行版装到系统里的程序一般没有仓库的[模型补丁](../../../src/sim/qemu-sim-machines.patch)。

## 在 OpenSSL 4 上编 U-Boot

咱们用 `v2026.10`。U-Boot 除了要在 ARM 上运行的部分，还要编一套在电脑上运行的工具。比如 `mkimage` 负责把内核和设备树等文件打包。笔者早期在 OpenSSL 4.1.1 上编旧版时，链接这套工具遇到了这行错误：

```text
/usr/bin/ld: rsa-sign.c:(.text+0x1906): undefined reference to `ENGINE_free'
```

[OpenSSL 4 删除了 ENGINE 接口](https://openssl-library.org/post/2025-12-18-remove-engines/)，`v2026.10` 的签名代码仍会引用它。咱们采用 Eddie Kovsky 的 [U-Boot PR 918](https://github.com/u-boot/u-boot/pull/918) 中修改源码的提交，让工具在 OpenSSL 3 及以上使用 Provider 接口。Provider 是新版 OpenSSL 用来提供密码算法和密钥访问功能的模块。仓库三块板的补丁清单引用[同一份补丁](../../../boards/common/patches/uboot/openssl-provider.patch)。本课手工应用一次，若您用 forge 已经应用过，就别重复操作。

下面的 `venv` 给咱们建一个独立的 Python 环境。SWIG 给 C 库生成 Python 绑定，打包工具 binman 需要通过这层绑定读写设备树。咱们让 U-Boot 自己编配套的 `dtc` 和绑定，不用伪造 Python 模块。

```sh
mkdir -p third_party/src/lesson
export LAB=$RK/third_party/src/lesson
python3 -m venv "$LAB/venv"
source "$LAB/venv/bin/activate"
python -m pip install setuptools swig pyelftools pyyaml jsonschema cryptography packaging pycryptodomex
git submodule update --init third_party/rkbin
git clone --depth 1 --branch v2026.10 https://github.com/u-boot/u-boot.git "$LAB/uboot"
git -C "$LAB/uboot" apply "$RK/boards/common/patches/uboot/openssl-provider.patch"
export CROSS_COMPILE=aarch64-linux-gnu-
export BL31=$RK/third_party/rkbin/bin/rk35/rk3568_bl31_v1.46.elf
export ROCKCHIP_TPL=$RK/third_party/rkbin/bin/rk35/rk3568_ddr_1560MHz_v1.25.bin
make -C "$LAB/uboot" ARCH=arm evb-rk3568_defconfig
make -C "$LAB/uboot" ARCH=arm -j8
"$LAB/uboot/tools/mkimage" -V
```

`ARCH=arm` 选的是 U-Boot 源码目录，具体用 64 位处理器由板型配置决定。`BL31` 和 `ROCKCHIP_TPL` 指向打包时要用的固件。笔者这次完整构建生成了 `idbloader.img` 和 `u-boot.itb`，模拟启动只取其中另一个产物 `u-boot.bin`。您直接用 `git apply` 会留下工作区改动，版本后缀可能带 `dirty`。笔者验证时用 `git am` 应用补丁，后缀里有本地提交号。

## 编一份能读串口、运行程序的小内核

咱们用 Linux 7.1 的 `tinyconfig` 生成精简配置，再打开串口和内存根文件系统等功能。`Image` 是内核本身，`gen_init_cpio` 是编内核时顺带生成的电脑端工具，能把程序和目录打成启动时解到内存里的文件包。

```sh
cd "$LAB"
curl -fLO https://cdn.kernel.org/pub/linux/kernel/v7.x/linux-7.1.tar.xz
echo '691f44797fbe790dc8a321604c927087526ad27b6d649925d60f8eed0a2564a0  linux-7.1.tar.xz' | sha256sum -c -
tar xf linux-7.1.tar.xz
cd linux-7.1
export ARCH=arm64
make tinyconfig
scripts/config -e PRINTK -e TTY -e SERIAL_8250 -e SERIAL_8250_CONSOLE \
  -e SERIAL_OF_PLATFORM -e SERIAL_8250_DW -e SERIAL_EARLYCON -e ARCH_ROCKCHIP \
  -e BLK_DEV_INITRD -e RD_GZIP -e BINFMT_ELF -e BINFMT_SCRIPT -e PROC_FS \
  -e SYSFS -e FUTEX -e POSIX_TIMERS -e MULTIUSER -e DEVTMPFS -e ARM_PSCI_FW \
  -e ARM_GIC_V3 -e COMMON_CLK -e OF -e KALLSYMS -e SYSCTL -e EXPERT -e SMP \
  -e UNIX98_PTYS -e SHMEM -e TMPFS -e POWER_RESET -e POWER_RESET_SYSCON \
  -e ARM_PSCI_CPUIDLE -e PRINTK_TIME -e BUG -e GPIO_CDEV -d WERROR
make olddefconfig
make -j8 Image
cd "$RK"
```

如果校验没有通过，请您停止解压，重新核对版本和下载文件。这里的 SHA-256 是笔者下载的压缩包摘要。配置里的 `SERIAL_8250_DW` 让内核能使用模拟串口，`PROC_FS` 提供 `/proc`，`UNIX98_PTYS` 则让咱们能在模拟机里再建虚拟串口。

## 看 U-Boot 把程序交给 Linux

咱们用[配套脚本](../examples/fit/run.py)连续启动两次。它每轮在临时目录里复制[时间工具源码](../examples/uptime/uptime.c)，改一处输出文字，再编出静态链接的 ARM64 程序。内核、设备树和启动参数都不变。下面的 `tee` 让您在终端看输出的同时保存一份记录。

```sh
set -o pipefail
python3 -u document/textbook/examples/fit/run.py "$LAB/linux-7.1" "$LAB/uboot" | tee "$LAB/boot.log"
```

和[第三篇读过的启动记录](../03-read-boot-log/01-power-on-to-login.md)相比，咱们这份 FIT 镜像多了一项 `ramdisk`。FIT 是 U-Boot 能读的一种打包格式，这次它装着内核、给内核的设备树和压缩的内存根文件系统。QEMU 把整份 FIT 放到模拟内存的 `0x20000000`，脚本等到自动启动倒计时才送回车，在 `=>` 后发出命令。以下是笔者第一次启动的节选，中间省略了校验和地址信息：

```text
=> setenv bootargs console=ttyS2,115200 earlycon rdinit=/init panic=-1
=> bootm 0x20000000
## Loading kernel (any) from FIT Image at 20000000 ...
## Loading ramdisk (any) from FIT Image at 20000000 ...
## Loading fdt (any) from FIT Image at 20000000 ...
Starting kernel ...
```

`Starting kernel` 是 U-Boot 打的。您再往下找 `Linux version 7.1.0`，那才是内核自己的输出。参数 `rdinit=/init` 要内核运行内存根目录里的 [init 程序](../examples/fit/init.c)。它挂载 `/proc`，启动时间工具，等子进程退出后检查返回值。咱们把两次对应的几行放在一起看：

```text
[    0.613152] Run /init as init process
rk-forge uptime v1 读到：0.66 1.84
0 时 0 分 0 秒
uptime exited successfully

[    0.602496] Run /init as init process
rk-forge uptime v2 读到：0.65 1.82
0 时 0 分 0 秒
uptime exited successfully
```

两次换算结果都是零秒，因为时间工具只打印整秒。咱们要是只看最后的换算结果，就分不出程序换过没有。您可以打开[两轮构建和启动记录](../examples/fit/boot.txt)，搜索 `rk-forge uptime`。这里 `v1` 和 `v2` 都是时间工具自己打印的，第二次读数更小也很正常，模拟机里的 Linux 重新启动过了。

咱们还让 `/init` 在每次开机自动启动一次[采集服务](../05-linux-applications/03-run-and-report.md)。它用虚拟串口发送一帧，确认采集程序写了日志后，特意让这个子进程异常退出。`/init` 确认退出原因后删掉模拟机里的旧样本，再启动一次服务。这样第二次看到的日志只能是新进程写的。

```text
collector: signal 9, restarting once
stats received=1 logged=1 sent=0 resent=0 dropped=0 errors=0 file_errors=0
collector: new sample after restart, clean stop
```

本次没有接收网络数据的程序，所以 `sent=0`。您看 `received=1 logged=1`，新进程已经重新打开串口，收到了数据并写进文件。脚本还检查正常关机消息，两轮都通过才返回零。这份最小系统没有登录程序，不会出现 `login:`。

## 动手检查

- [ ] 我能在每次启动里分别找到 U-Boot 的 `bootm`、内核版本和时间工具的版本标记。
- [ ] 我能指出哪一行证明采集程序重新启动后读到了新数据。
- [ ] 我能解释为什么模拟机的开机时长和电脑的不同。

**作者复做记录**（2026-12-16）：笔者在 Arch Linux 的 WSL 2 环境中，用 QEMU 11.1.0 加仓库补丁，U-Boot v2026.10 加 Provider 补丁，GCC 16.2.0 和 Linux 7.1.0 完成两轮启动。模型配置为四核、1 GiB 内存。[简化设备树](../../../boards/rk3568-atk/sim/rk3568-lite.dts)指定 `serial@fe660000` 为 `serial2`。模型没有重现存储介质的物理行为，本课不验证闪存可靠性、外设电气特性或硬件加速性能。这里验证了自编 `/init` 的一次重启策略，没有运行 systemd，也没有测试 RK3588 模型。
