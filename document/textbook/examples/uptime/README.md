# uptime：读出开机时长

新教材「第一个 Linux 程序」的配套程序。它读 `/proc/uptime` 的第一列，把开机秒数换算成天、时、分、秒。给它一个数字参数时不读文件，直接换算，用来单独检验换算逻辑。环境变量 `UPTIME_FILE` 可以换成别的文件，给测试用。

## 构建与测试

```sh
make                                      # 本机编译，产物 ./uptime
make test                                 # 编译后运行固定输入测试
make CROSS=aarch64 CC=aarch64-linux-gnu-gcc   # 交叉编译 ARM64，产物 ./uptime-aarch64
make clean
```

## 固定输入与期望输出

| 输入 | 退出码 | 标准输出 | 标准错误 |
| --- | --- | --- | --- |
| `./uptime 3661` | 0 | `1 时 1 分 1 秒` | |
| `./uptime 93784` | 0 | `1 天 2 时 3 分 4 秒` | |
| `./uptime abc` | 1 | | `第一列不是数字：abc` |
| `./uptime 12x` | 1 | | `第一列后面有意外的字符：12x` |
| `UPTIME_FILE=/不存在的路径 ./uptime` | 1 | | `打不开 /不存在的路径：No such file or directory` |
| 文件首列是 `abc` | 1 | `读到：abc 100.00` | `第一列不是数字：abc 100.00` |

完整用例在 `test.sh` 里，共 13 个，每个用例分别比较退出码、标准输出和标准错误。

## 验证记录

- 2026-12-16，x86_64 电脑，GCC 16.2.1：`make` 无警告，`make test` 13 个用例全部通过。同一台电脑上 `/proc/uptime` 读到 `146159.60`，程序输出 `1 天 16 时 35 分 59 秒`。
- 同日，`aarch64-linux-gnu-gcc`（GCC 16.2.0）交叉编译成功。`file` 显示 ELF 64-bit、ARM aarch64、dynamically linked，`readelf -d` 只依赖 `libc.so.6`，解释器是 `/lib/ld-linux-aarch64.so.1`。后来安装 QEMU 用户态模拟器，ARM64 动态版本与 ARM32 静态版本均用 3661 秒核对通过。另见 [FIT 两次启动实验](../../04-build-from-source/05-qemu-system-boot.md)。
- 开发板上的运行记录还没有。RK3506B 是 32 位 ARM，要另装 `arm-none-linux-gnueabihf-gcc` 这类工具链。RK3568 和 RK3588 若要使用上面的动态程序，还得核对系统里的加载器和运行库版本。
