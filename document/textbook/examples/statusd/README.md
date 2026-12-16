# statusd：串口采集与 TCP 转发示例

collector 从串口收帧，加时间戳写日志文件，同时经 TCP 转发给监控端 monitor。连接断开时进入缓存模式，每秒重连一次，恢复后按序号补发，行尾带 resent=1 标记。帧解析器复用 [`../serial`](../serial/README.md) 的 frame.h 和 frame.c，帧固定 6 字节：`A5 5A | seq(u8) | value(u16 小端) | check(u8)`。

## 构建

```sh
make         # 编出 collector 和 monitor
make test    # 跑集成测试，通过打印 ok
make clean
```

## 用法

```sh
./collector <tty路径> [--log 文件] [--host 地址] [--port 端口] [--queue 条数]
./monitor <端口>
```

collector 的默认值：日志 `./statusd.log`，监控端 `127.0.0.1:18555`，队列和补发缓存各 64 条。缓存满了丢最旧的一条，计入 dropped。收到 SIGINT 或 SIGTERM 后停线程、关文件和串口，打印一行统计再以 0 退出。SIGXFSZ（日志写不进，例如磁盘写满）按文件不可写处理：停写文件、计入 file_errors、保留缓存并继续发网络。

用 `kill -USR1 进程号` 可查询当前统计，不会停止采集。监控程序只在 `127.0.0.1` 监听指定端口，把收到的每条记录打印成一行，对端断开后继续等下一个连接。

## 测试用例

| 用例 | 做法 | 核对内容 |
| --- | --- | --- |
| 断网补发 | 发 30 帧后 kill -TERM 杀掉 monitor 模拟断网，再发 20 帧，重起 monitor | 补发的 seq 31 到 50 都带 resent=1，无重复无缺口，统计为 received=50 logged=50 sent=30 resent=20 dropped=0 errors=0 file_errors=0 |
| 磁盘写满 | 子 shell 里 `ulimit -f 2` 限制日志文件大小，发 100 帧 | 收到 100 帧，file_errors 增长，离线缓存满后丢 36 条，TERM 后退出码为 0 |

## 验证记录

2026-12-16，Arch Linux on WSL 2（用户 charliechen），bash 5.3.20，gcc 16.2.1，GNU Make 4.4.1，socat 已装。`make test` 通过，打印 ok，退出码 0。systemd 单元未运行：该会话连不上 systemd 用户总线（`systemctl --user` 报 Failed to connect to user scope bus），模板替换路径后通过静态检查。另在 [QEMU 实验](../../04-build-from-source/05-qemu-system-boot.md) 中验证了自编启动程序的自动启动、异常重启和正常停止。
