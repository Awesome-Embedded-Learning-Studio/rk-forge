# 从源码构建 RK3506B 系统

这里以正点原子 RK3506B（配置名 `aes`）为例，生成能写入开发板的系统镜像。只想学 Linux 或练习写应用，可以直接从[入门教材](../../textbook/index.md)开始，不需要下载内核源码。

## 1. 检查开发环境

在 Linux 终端里进入仓库根目录。Windows 用户可以参考 [WSL 2 环境准备](../host/00_wsl2.md)。构建工具需要 Python 3 和 PyYAML 6 或更新版本。在 Ubuntu 中可以用虚拟环境安装，避免改动系统的 Python 软件包：

```bash
sudo apt install python3-venv
python3 -m venv .venv
source .venv/bin/activate
python3 -m pip install -e .
forge doctor --board aes
```

`doctor` 只检查环境，不会自动安装软件。按输出的提示补齐缺少的工具。例如，缺少 `mkfs.ubifs` 和 `ubinize` 时，在 Ubuntu 中安装 `mtd-utils`。重新打开终端后，在仓库根目录执行 `source .venv/bin/activate`，就能继续使用 `forge`。

## 2. 核对交叉编译器

电脑和开发板的处理器不同，所以要用交叉编译器在电脑上生成开发板能运行的程序。查看[板卡配置](../../../boards/aes/board.yaml)实际使用的工具目录和命令前缀：

```bash
forge config --board aes --emit-env
```

如果检查提示缺少 `arm-none-linux-gnueabihf-gcc`，从 [Arm 下载页](https://developer.arm.com/downloads)选择对应版本的 GNU Toolchain，让 `TOOLCHAIN_BIN_DIR` 指向解压后的 `bin` 目录。Ubuntu 软件包 `gcc-arm-linux-gnueabihf` 的命令前缀不同，不能直接替代。再次执行 `forge doctor --board aes`，检查通过后再构建。

## 3. 一条命令构建

```bash
forge all --board aes      # setup → build → pack → assemble（默认 NAND，带首启置备）
```

`forge` 是单一入口编排器，按 DAG 跑各 stage，输入没变的 stage 用内容哈希跳过。常用子命令：

```bash
forge setup   --board aes            # 初始化 rkbin submodule + 拉源码树 + WiFi 驱动 + 应用补丁库（git am）
forge build   --board aes            # 编 kernel + u-boot + rootfs（make 内部增量）
forge pack    --board aes            # 打 loader + FIT + stage/ubifs rootfs
forge pack-sd --board aes            # 打可启动 SD 卡镜像（复用 NAND pack 产物）
forge assemble --board aes --variant sd     # 组 RKFW SD 卡 update.img（本板 ROM 只认 RK-tool 卡）
forge assemble --board aes --variant nand   # 组 NAND update.img
forge status  --board aes            # 哪些 stage 是最新
forge clean   --board aes --full     # 干净重建
```

默认构建生成 `out/aes/update.img`。显式指定 `--variant nand` 时生成 `update-nand.img`，`--variant sd` 对应 `update-sd.img`。

## OpenWrt rootfs profile（可选）

上面默认走 buildroot rootfs。想要 OpenWrt（opkg / LuCI / kmod 完整体验），同一条 `forge` 加 `--rootfs openwrt` 即可——OpenWrt 自建 kernel + musl rootfs（kmod vermagic 天然匹配），rk-forge 照样负责 RK 专属打包，NAND 和 SD 两条路都板上验证过：

```bash
forge all      --board aes --rootfs openwrt            # → update.img（NAND，首启从 RAM 置备 UBIFS）
forge assemble --board aes --rootfs openwrt --variant sd   # → SD 卡镜像（ext4 rootfs）
```

默认使用 Buildroot。切换到 OpenWrt 时，两种配置共用输出目录，请先备份要保留的镜像。构建和添加软件包的方法见 [OpenWrt 教程](../openwrt/00_openwrt.md)和[板级说明](../../../rootfs/aes/openwrt/README.md)。

## 4. 将镜像写入开发板

请先核对开发板型号和目标存储设备，备份原有数据。写入镜像会覆盖目标设备上的内容。

- **SD 卡**：`forge assemble --board aes --variant sd` 出的镜像用 Rockchip SD 卡工具写入（本板 ROM 只从 RK-tool 卡启动，裸 `dd` 的 SD 不认）。
- **NAND**：Windows 用 RKDevTool，或 Linux 用 `rkdeveloptool`（Maskrom 模式）。

烧录、上电引导、UART 抓 log 的逐步操作见 [引导启动](index.md)与 [SD 卡启动](../sd-boot/index.md)。
