# uptool：把小工具改成能反复使用的程序

新教材「Linux 应用编程」单元 A 的配套程序。它在上一篇 `uptime` 的基础上做了三件事：给程序加命令行参数，把读文件和换算拆成独立的源文件，再用 `--raw` 演示 Linux 的 open/read 接口一次读不完一整行该怎么处理。

## 命令行

```sh
./uptool                    # 读 /proc/uptime，环境变量 UPTIME_FILE 可换文件
./uptool 3661               # 不读文件，直接换算给定的秒数
./uptool --file PATH        # 读 PATH 的第一列
./uptool --raw              # 用 open/read 循环版本读
./uptool --raw --file PATH  # 两者组合
```

坏数据退出码 1，原因打到标准错误：文件打不开、文件为空、首列不是数字、首列带多余字符各有提示。正常输出与 `examples/uptime` 一致，例如 `1 时 1 分 1 秒`、`1 天 2 时 3 分 4 秒`。

## 文件

| 文件 | 职责 |
| --- | --- |
| `uptool.c` | main 与命令行参数解析 |
| `uptime_read.h/.c` | 读文件：fopen/fgets 版本与 open/read 循环版本，读到的原文放进 `struct uptime_sample` |
| `duration.h/.c` | 秒数换算成 `struct duration` 并打印 |
| `Makefile` | 编多个源文件，带 test、clean 目标 |
| `test.sh` | 16 个用例，每个比较退出码、标准输出、标准错误 |

## 构建与测试

```sh
make            # 编出 ./uptool
make test       # 编译后运行全部用例
make clean
```

## 用例一览

| 用例 | 期望 |
| --- | --- |
| `./uptool 3661` | 退出码 0，输出 `1 时 1 分 1 秒` |
| `./uptool 0` | 退出码 0，输出 `0 时 0 分 0 秒` |
| `./uptool 93784` | 退出码 0，输出 `1 天 2 时 3 分 4 秒` |
| `./uptool abc` | 退出码 1，stderr `第一列不是数字：abc` |
| `./uptool --bogus` | 退出码 1，stderr 提示不认识的选项和用法 |
| `--file` 指向不存在的文件 | 退出码 1，stderr `打不开 …：No such file or directory` |
| 空文件 | 退出码 1，stderr `… 里没有内容` |
| 首列是 `abc` | 退出码 1，stdout 打出读到的一行，stderr 说明不是数字 |
| 首列是 `12x` | 退出码 1，stderr 说明有意外字符 |
| `--file` 正常样本 | 退出码 0，两行输出 |
| `--raw` 正常样本 | 同上，走 open/read 路径 |
| `--raw` 配 fifo 分两次写入 | 写入端隔 1 秒写 `36` 和 `61.00 1.00\n`，程序拼出 `3661.00`，仍输出 `1 时 1 分 1 秒` |

完整期望值以 `test.sh` 为准。

## 验证记录

- 2026-12-16，x86_64 电脑（WSL 2 内核 6.18.33），GCC 16.2.1：`make` 无警告，`make test` 16 个用例全部通过。同一台电脑上 `/proc/uptime` 读到 `151683.05 3012500.43`，程序输出 `1 天 18 时 8 分 3 秒`。
- 同日，GDB 18.1 走通三个调试会话：空指针段错误与 backtrace、`fopen` 返回 NULL 后查看 `errno` 与 `strerror`、把换算里的 3600 改成 360 后单步看 `hours` 算错。临时改坏的源码没有留在交付文件里。
- 开发板上的运行记录还没有。程序只用了 C 标准库和 POSIX 接口，交叉编译后可在板端验证，这半步留给有板的读者。
