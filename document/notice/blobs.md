# RK3506B 闭源固件清单

本页记录 RK3506B 启动时用到的固件。其他开发板的启动过程见 [RK3568 引导启动](../tutorial/rk3568/01_boot.md)和 [RK3588 平台与启动链](../tutorial/rk3588/00_platform.md)。

## 为什么需要这些固件

Rockchip 启动需要在任何开源代码跑起来之前先初始化 DDR。这段初始化藏在 Rockchip 闭源的 TPL/SPL blob（`rkbin`）里。截至 2026 年（FOSDEM 2026），RK3506 还没有完全开源的 DDR-init 替代，所以 `rkbin` 是**硬依赖**。

除此之外——Linux 内核、U-Boot proper、设备树——**全是开源主线**。

## 当前闭源 blob

| Blob | 来源 | 作用 | 可替代？ |
|---|---|---|---|
| RK3506 DDR bin（`bin/rk35/*ddr*`） | github.com/rockchip-linux/rkbin | U-Boot 之前初始化 DRAM | **否**（2026）——RK3506 尚无开源 DDR init |
| TPL/SPL loader 阶段 | rkbin | 早期引导，喂给 U-Boot proper | 部分——U-Boot proper 开源；pre-U-Boot 阶段不开源 |

## rk-forge 怎么管理它

- 启动固件来自 `third_party/rkbin/` 子模块。[引导固件打包程序](../../src/forge/pack/loader.py)和 [FIT 镜像打包程序](../../src/forge/pack/fit.py)使用同一套固件。
- 目标（远期）：追踪 / 贡献开源 DDR-init，让这张表缩水。更新先落到这里。
- SPL 会校验 tee 固件。混用两个来源的固件可能触发 `optee Bad hash`。

## NAND 打包：闭源二进制（非 blob，但也不开源）

"源码 → 可烧 update.img" 的管线现在只调用**一个**精简的 Rockchip ELF（`boot_merger`，打 loader idblock）；另外两个已被 forge 的 Python 打包器取代：

| 工具 | 角色 | 可替代？ |
|---|---|---|
| `boot_merger` | 把 DDR+usbplug+SPL blob 包进 RK idblock（loader） | 部分——blob 是硬依赖；packer 在某些 rkbin 树里有开源重实现，但无干净 drop-in |
| `afptool` | 组装 RKAF 容器 | 已由 [Python 打包程序](../../src/forge/tools/rkfw_pack.py)替代 |
| `rkImageMaker` | 添加 RKFW 头和引导固件 | 同一个 Python 程序负责这一步 |

FIT 打包器 `mkimage` 是**开源主线**，forge 用 `third_party/src/uboot/tools/mkimage`（2026.07-rc4），不用 vendor 2017.09 那份。

### loader 字节差（诚实的边）

`pack-loader.sh` 用 `boot_merger` 从公开子模块复刻 loader（DDR v1.06 + usbplug v1.03 + SPL v1.12，281024 B）。它与 ATK 出厂的 `rk3506-vendor-loader.bin`（270784 B）**非字节一致**：`boot_merger` 内嵌构建时间戳、idblock 布局略有不同（~6 KB）。公开复刻 loader 的板上启动已验证；出厂 loader 留作回归基线。

## 许可

`rkbin` 内容是**不可再分发的专有 Rockchip 固件**。**不要**把 blob 文件拷进本仓库，仅通过 pinned 子模块引用。
