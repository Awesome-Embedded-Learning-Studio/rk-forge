# serial：串口收发与帧解析

从串口字节流里解出 6 字节定长帧的收发演示程序，配套正文
[`05-linux-applications/02-first-frame-from-serial.md`](../../05-linux-applications/02-first-frame-from-serial.md)。

## 帧格式

固定 6 字节，定义在 `frame.h`：

| 偏移 | 字段 | 宽度 | 含义 |
| --- | --- | --- | --- |
| 0 到 1 | 帧头 | 2 字节 | `A5 5A` |
| 2 | seq | 1 字节 | 帧序号，发送端从 1 递增 |
| 3 到 4 | value | 2 字节 | 小端 16 位整数，发送端填 seq*10 |
| 5 | check | 1 字节 | 校验，`(seq + value 低字节 + value 高字节) & 0xFF` |

## 文件

`frame.c`/`frame.h` 是纯函数的解析器状态机：喂一个字节，返回 0（没凑齐）、
1（解出一帧）或 -1（校验失败，整帧丢弃并重新找帧头）。不碰文件和终端，
可以被单元测试直接调用。

`serial_rx.c` 打开 tty，用 termios 设 raw、115200 波特、8N1、关回显、
VMIN=0 VTIME=0，配合 poll 等数据；`--timeout 毫秒` 无数据就退出。
`--busy` 改用非阻塞 read 空转，用来对比处理器占用。

`serial_tx.c` 参数：`--count N`（帧数，默认 20）、`--split K`（每次 write
K 字节，默认 6）、`--delay 毫秒`（每次 write 的间隔，默认 10）、
`--corrupt K`（把第 K 帧的校验字节改坏一位）、`--drop-half`（最后一帧只发
前 3 字节就退出）。

## 构建与测试

```sh
make        # 编出 serial_rx 和 serial_tx
make test   # 跑 test.sh
make clean
```

测试用 `socat -d -d pty,raw,echo=0 pty,raw,echo=0` 造一对虚拟串口，从
socat 的 stderr 解析出两个 `/dev/pts/N`。发送端按 `--split 1/2/3/6` 各发
20 帧，接收端解出的 seq 必须是 1 到 20；再发一次校验坏的第 3 帧（期望
err=1，其余 19 帧完好）和一次 `--drop-half`（期望 partial=1）。每个用例
的接收端在 500 毫秒无数据后退出，比对接收端全部输出。结束时杀掉 socat。

## 用例表

| 用例 | 发送端 | 接收端期望 |
| --- | --- | --- |
| 整帧发 | `--count 20 --split 6` | seq 1 到 20，total=20 ok=20 err=0 partial=0 |
| 一字节一发 | `--count 20 --split 1` | 同上 |
| 两字节一发 | `--count 20 --split 2` | 同上 |
| 三字节一发 | `--count 20 --split 3` | 同上 |
| 校验坏 | `--count 20 --split 6 --corrupt 3` | seq 1、2、4 到 20，total=20 ok=19 err=1 partial=0 |
| 半帧 | `--count 11 --split 6 --drop-half` | seq 1 到 10，total=10 ok=10 err=0 partial=1 |

## 验证记录

2026-12-16，Arch Linux on WSL 2（内核 6.18.33.2-microsoft-standard-WSL2），
gcc 16.2.1，GNU Make 4.4.1，socat 1.8.1.3。`./test.sh` 六个用例全部通过
（输出六行 ok，退出码 0）。

处理器占用对比，同一次 20 帧、`--split 2`、`--delay 10` 的发送下读
`/proc/<pid>/stat` 的 utime+stime（时钟每秒 100 拍）：

| 模式 | utime | stime | 合计 |
| --- | --- | --- | --- |
| poll | 0 拍 | 0 拍 | 0 拍（约 0 ms） |
| --busy | 33 拍 | 104 拍 | 137 拍（约 1370 ms） |

这是本机的一次测量，busy 模式在约 1.3 秒的收发过程里几乎占满一个核心，
poll 模式的时间片少到统计不出来。换个机器数字会不一样，量级关系是稳的。

没做的部分：真实的 UART 硬件收发没有测，本机没有开发板；pty 上参数
（波特率等）照设但不影响传输，见正文说明。
