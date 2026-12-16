# Ch0 — 路线图：为什么是 RK3506，为什么 mainline-first

这卷用正点原子 RK3506B 观察 Linux 启动。第一次读串口记录的读者可以先对照[两次开机](../../textbook/01-first-power-on/04-no-board-log-walkthrough.md)，再回来看这块板的启动细节。

## 为什么从主线源码开始

主线指 U-Boot 和 Linux 各自项目维护的源码。用这些源码启动一块具体的板子，需要知道哪些硬件已经有驱动，哪些接线还得在设备树里告诉内核。设备树就是描述板上硬件及其连接的文件。

这卷会用串口输出判断走到了哪一步。看到 `=>` 时，可以和引导程序 U-Boot 交互。再往后，Linux 内核接手，系统启动登录程序，串口才会显示 `rk3506 login:`。

## 咱们手上这块板

这本书从头到尾的主角就一块板，也就是正点原子（ATK）出的那块 RK3506B 开发板，咱们要在它身上反复折腾。咱们管它叫“AES 板”，AES 是 Awesome Embedded Studio（咱们工作室）的缩写，给这块咱们亲手移植的上层 SDK 冠上自己的别名，顺便也避开了 ATK 这个正点原子的商标。它的样子朴素得很，也挺可爱的：CPU 是三个核的 32-bit ARM Cortex-A7，外加的还有一颗 M0 协处理器。板载的内存是 512MB DDR3，存储用的是 Winbond 的 W25N04KV，一颗 512MB 的 SPI-NAND。面板上有两个 RJ45 网口、一块 800×1280 的屏接口，WiFi 靠一个插在 USB 上的 RTL8733BU dongle。

开发机的配置不需要多豪华。笔者自己是在 WSL2（Ubuntu）里干完所有事的，WSL 只给了几个 G 内存，照样愉快地把活干完了。16GB 内存的规格是隔壁 RK3588 群的事，轮到 RK3506 这个量级的板子就用不到了。交叉工具链用的是 `arm-linux-gnueabihf`（Arm GNU Toolchain 15.2，当年的声明住在 `config/toolchain.conf` 里，那文件后来随 cce9f63 退役了，继任的是 [boards/aes/board.yaml](../../../boards/aes/board.yaml) 的 `toolchain:` 块，`forge` 编排器自动选用的还是它）。RK3506 的核是 Cortex-A7、带硬浮点，所以工具链后缀是 `hf`，⚠️ 千万别手滑装成 soft-float 的那个 `gcc-arm-linux-gnueabi`，不然咱们会在一个完全想不到的地方收获一堆链接错误。具体的环境检查咱们放到 [Ch1](01_toolchain.md) 再细讲，这里咱们只要记下一件事：一块 RK3506B 板子、一根串口线、一台装了 WSL2 的机器，就足够了。

## 启动链：链长什么样，哪里闭源、哪里开源

这一段是整本书的技术坐标系，咱们得把这段坐标系画清楚，后面所有的折腾才有了安放的地方。RK3506 从上电到咱们能在串口敲下回车，要经过的是这样一条链：

```
ROM(片上固化) → rkbin(TPL/SPL, 闭源) → U-Boot(主线, 开源) → Linux(主线, 开源) → rootfs → init
```

咱们把它当成一场接力赛来看。第一棒是芯片里烧死的 BootROM，它干不了什么大事，只负责把下一段的代码从 SPI-NAND 搬进内存、交棒。真正把内存点活的是第二棒的 rkbin。这里有个绕不开的硬现实：RK3506 的 DDR 初始化代码 Rockchip 没有开源，它就藏在 rkbin 的 TPL/SPL blob 里。在 BootROM 跳进来、任何开源代码都还没跑起来的那段时间里，DRAM 必须已经初始化好了，否则后面的一切都是空中楼阁。这也是为什么咱们在 [blobs.md](../../notice/blobs.md) 里把这件事写得很死。rkbin 是当前唯一绕不开的闭源依赖，整个项目对 blob 的态度是“暂时用着、诚实记录、盯着消除路径”，而不是假装它不存在。

咱们可能会问：既然 U-Boot 都开源了，咱们自己写一段 DDR 初始化不就完了？咱们自己趟过一遍（内部叫方案 A），其实没走通。主线 U-Boot 里其实有 RK3506 的 SoC 级驱动，包括 sdram 初始化的框架，用它编出来的 loader 是能把 DDR 点起来的，串口打出了那行 `DDR d27ac532c4 ... fwver: v1.06`，证明 BootROM 加载了咱们的 idblock。但到了该由咱们自己的 SPL 出 banner 的地方，输出却变成了全波特率的乱码，SPL 在 DDR 之后的那一瞬间就崩了。RK3506 的 DDR init 之所以难自研，是因为它跑在整个链最前面的那段极早期（还没有 RAM、也还没有 C 运行时），全靠对 DDR PHY 寄存器的裸 poke 加一套私有的 training 算法，而这套参数 Rockchip 没给源码。偏偏这块板又没引出 JTAG，崩在 SPL 里咱们连一行打印都抓不到，只能一遍遍地改、烧、盯着满屏乱码猜。所以现状很诚实：咱们借原厂的 DDR/SPL/OP-TEE blob 把链跑通，自己的 SPL 那一段还在趟，这就是纯主线 boot 目前唯一卡住的地方。

rkbin 把 DDR 点亮、把环境搭好了之后，它就把接力棒交到了 U-Boot 手里，从这里往后就全是主线开源代码了。咱们用的 U-Boot 是主线 2026.07，Linux 用的是主线 7.1，rootfs 是 buildroot 出来的 busybox。整条链最关键的一点，是闭源与开源之间的分界线，它就画在 rkbin 之后的位置上。rkbin 之前咱们借的是原厂的 blob。过了 rkbin 这道分界（从 U-Boot 到 init），每一行的源码都能在主线仓库里翻到、能 `git bisect`、能打补丁。这也是为什么后面 Ch2 咱们会花一整章去和 rkbin 较劲：它就卡在链的咽喉上，咱们搞不定它，后面的一切全白搭。

> 本次实验用 Rockchip 提供的 `rkbin` 固件初始化内存。使用主线 U-Boot 和 Linux，并不代表从上电开始的每一步都有公开源码。

## 一件很重要的事：主线已经准备好了

讲完了链的结构，接下来咱们要回答一个更关键的问题：整条路到底走不走得通？答案藏在 2026 年的几个事实里，每一条咱们都核实过，不是从道听途说来的。RK3506 的 pinctrl 和 clock 支持，是从 Linux 6.19 开始进的主线（Linus Walleij 那一拉）。但 6.19 已经 EOL 了，所以目标定在了更新的 7.1 上。U-Boot 那边倒是干脆，SoC 级别的支持（Jonas Karlson 的 v2 系列）已经整个合并进了主线 U-Boot，跟着 2026 版一起发了。

咱们把上面两条线索连起来，会得到一个对咱们非常有利的判断：对于咱们“用主线把 RK3506 启动起来”的目标，整个 RK-SDK 其实坍缩成了两样东西。一样是 rkbin 那颗绕不开的 DDR blob，另一样则是一块板级的设备树（`.dts`），上游主线有了 SoC 级的支持，却还没有对这块具体板子的描述。而这块板级 DT，恰恰是 rk-forge 要写、要贡献、要往上游推的东西。咱们是站在已经就绪的主线地基上，补上最后那块属于咱们这块板的拼图，而不是从零拼一堆补丁、强行去启动一颗没人管的芯片。它比咱们想象中可行，也比那些热门芯片的同质化活计有意思得多。

## 厂商镜像能启动，自己打包的为什么不行？

厂商提供的板级支持包（BSP）里有一套能在这块板上工作的配置。换用主线源码后，如果启动中断，可以把两套镜像放在一起，检查引导程序实际读到了什么。

例如，早期引导程序 SPL 加载 U-Boot 时曾报 `Unsupported hash algorithm`，意思是不支持指定的校验算法。可厂商的打包脚本和我们的配置用的都是 SHA-256。用 `dumpimage` 查看两份 FIT 镜像（把启动文件和说明信息放在一起的镜像）后，我们发现两份镜像存放校验信息的节点结构不同。修改[打包程序](../../../src/forge/tools/fit_pack.py)，让 SPL 能按预期找到这些信息，才解决了问题。

## 本卷的实验顺序

第一章准备交叉编译器。第二章构建 U-Boot，观察串口是否出现它的版本信息。第三章加入这块板的设备树，检查 Linux 启动时识别了哪些硬件。

如果串口输出和示例不同，先找到最后一条相同的记录，再按日期查[工程笔记](../../notes/)。

## 成功长这样

说了这么多，最后咱们看一眼整条路走到头是什么样。下面这段是从咱们最近一次全链板上验证的串口日志里截出来的（[boot-sdl-2026-06211109](https://github.com/Awesome-Embedded-Learning-Studio/rk-forge/blob/26776eba4a6095d2bc790dae778f4f79d3b500fc/document/logs/boot-sdl-2026-06211109.txt)），咱们一个字都没合成：

```
DDR d27ac532c4 typ 25/03/11-14:46:28,fwver: v1.06
...
DDR3, 750MHz
BW=16 Col=10 Bk=8 CS0 Row=15 CS=1 Size=512MB

U-Boot SPL 2017.09-g80d18cf0259-250930 ... fwver: v1.12
## Checking uboot 0x00800000 ... sha256(90347127d8...) + OK

U-Boot 2026.07-rc4-g7e23760a5650 (Jun 21 2026 - 02:50:05 +0000)
Model: Rockchip RK3506 Evaluation Board (ATK RK3506B)
DRAM:  512 MiB
```

咱们注意看整条链的每一个环节是怎么交接的：rkbin 的 DDR init 把 512MB 内存点亮，然后交到主线 U-Boot 2026.07 的手上，hash 校验也全过了。接着 U-Boot 自动从 SD 卡把 kernel 拉了起来——

```
Hit any key to stop autoboot: 0
MMC read: dev # 0, block # 16384, count 20480 ... 20480 blocks read: OK
## Loading kernel from FIT Image at 04000000 ...
Starting kernel ...

Linux version 7.1.0-00016-gbded0f841093 ... #1 SMP Sat Jun 20 19:20:53 CST 2026
Machine model: AES RK3506B Board
```

主线 7.1 的内核起来了，认出了咱们写的板级 DT（`AES RK3506B Board`），三核 SMP 也全部就位了。到了最后，rootfs 挂上了，init 也跑了起来：

```
EXT4-fs (mmcblk0p3): mounted filesystem ... r/w with ordered data mode.
VFS: Mounted root (ext4 filesystem) on device 179:3.
Run /sbin/init as init process
...
Welcome to rk-forge buildroot
rk3506 login: root
```

`rk3506 login:`——等你读完这本书，咱们手上的板子，能从一根空的 SPI-NAND（或一张 SD 卡）一路跑到这一行。全程咱们已经替你探过一遍了，现在换咱们带你走。给板子拍张照不过分，然后咱们 [Ch1](01_toolchain.md) 见。
