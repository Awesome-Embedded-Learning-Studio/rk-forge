---
title: 从单片机串口收到第一帧数据
---

# 从单片机串口收到第一帧数据

> 单片机那头往串口写一串字节，电脑这头把它读回来，中间隔着电平、波特率和一条会随时断续的字节流。咱们这一章在电脑上把接收的整套流程走一遍：造一对虚拟串口，设好参数，从字节流里认出定长的一帧，再用 poll 等数据，顺手量一量空转和等待差多少处理器时间。
>
> 配套程序在 [`examples/serial/`](../examples/serial/README.md)，一个纯函数的帧解析器，加一个接收程序、一个发送程序和一个测试脚本。四个文件加起来四百来行，每一行咱们都会路过。这一课的程序从零写，和上一课的 uptool 不共用代码，共用的是上一课练出来的读源码和看报错的办法。

[篇目录](index.md) · [入门教材](../index.md)

## 没有开发板，就用一对虚拟串口练手

在电脑上写串口程序，得有一头能说话。手边有开发板的读者当然可以把板子接上，但没有板子的日子不该停下来，咱们用 socat 造一对"伪终端"来顶：伪终端（pseudo-terminal，简称 pty）是 Linux 提供的一种成对的设备，一头写进去的字，另一头能读出来，行为和一条串口线很像，只是背后没有任何硬件。

请您从仓库根目录进入示例目录，编出收发程序，再让 socat 在后台连接一对虚拟串口。需要电脑上安装 `socat`，Ubuntu 可用 `sudo apt install socat`。

```sh
cd document/textbook/examples/serial
make
socat -d -d pty,raw,echo=0 pty,raw,echo=0 2> socat.log &
bridge=$!
sleep 1
cat socat.log
```

我在本机跑出来的日志是这三行：

```text
2026/12/16 14:20:14 socat[7] N PTY is /dev/pts/0
2026/12/16 14:20:14 socat[7] N PTY is /dev/pts/1
2026/12/16 14:20:14 socat[7] N starting data transfer loop with FDs [5,5] and [7,7]
```

`-d -d` 让 socat 把过程打到标准错误，咱们重定向进 socat.log，里面那两行 `PTY is /dev/pts/0` 和 `/dev/pts/1` 就是这对串口两头的路径。`raw` 表示这对设备不做加工，`echo=0` 表示不回显，一头写进去什么，另一头读到的就是什么。您跑的时候编号未必是 0 和 1，看您自己的日志。后文我用 `/dev/pts/0` 当接收端、`/dev/pts/1` 当发送端，您替换成自己的两个路径就行。

这对虚拟串口和真串口线不像在哪，咱们得说清楚，免得把练习里看到的现象错搬回硬件。虚拟串口没有电平这回事，也没有真正的波特率，参数您照样设，115200 也好、9600 也好，程序照收不误，因为字节在内存里直接转手。真串口线上，两头必须约好同一个波特率，发送方按时间节拍拉高拉低电平，接收方按同样的节拍采样，对不上读出来的就是乱码。

您把板子接上电脑时，还有几件事要在动手前核对。电平要对：单片机串口的 TTL 电平常见 3.3 V 和 5 V 两种，电脑用的 RS-232 电平是负 12 V 到正 12 V 之间摆动，直接相连会烧引脚，中间要接电平转换芯片。接线要交叉：这头的 TXD（发送）接那头的 RXD（接收），两头都这么接，还要共地，地不连，电平没有参照点。另外避开调试串口，第一篇里那位操作员敲命令用的就是它，内核的启动日志也在往那条线上打，您把应用数据混进去，两边都看不清。

## 用 cat 和 echo 确认这对串口是通的

设备有了，咱们花十秒确认它真能传字。一头用 echo 写，另一头用 cat 读：

```sh
echo -n "hello" > /dev/pts/1
timeout 1 cat /dev/pts/0
```

我跑的时候 cat 打出一个 hello 后安静下来，被 timeout 一秒后收掉：

```text
hello
```

`echo -n` 的 `-n` 是不加换行，写进去的就是五个字母。cat 在另一头读到五个字母，打印，然后接着等，等不到更多的字。这对设备通了。您能从输出确认五个字节都到了，至于 cat 调用了几次读操作，单看屏幕还不知道。

## 用 termios 把串口设成咱们要的样子

Linux 把串口当作终端设备（tty，teletype 的缩写，历史上是电传打字机）管理，终端设备默认带着一层为人设计的加工：回显您敲的键、把回车翻译成换行、按行缓冲。咱们要传的是二进制字节，这些加工一样都不能要。设置这些行为靠 termios，它是 Linux 提供的一组终端参数，配置在 `serial_rx.c` 里就一个函数：

```c
static int setup_serial(int fd)
{
    struct termios tio;

    if (tcgetattr(fd, &tio) != 0) {
        perror("tcgetattr");
        return -1;
    }
    cfmakeraw(&tio);                       /* 关掉一切加工：不做行编辑、不翻译换行 */
    cfsetispeed(&tio, B115200);            /* 输入波特率 */
    cfsetospeed(&tio, B115200);            /* 输出波特率 */
    tio.c_cflag |= CREAD;                  /* 允许接收 */
    tio.c_cc[VMIN] = 0;                    /* read 不等待：有多少拿多少 */
    tio.c_cc[VTIME] = 0;                   /* read 也不定时限，配合 poll 用 */
    if (tcsetattr(fd, TCSANOW, &tio) != 0) {
        perror("tcsetattr");
        return -1;
    }
    return 0;
}
```

逐项说。`tcgetattr` 把现在的参数读进 `struct termios`，咱们在它上面改，改完一次 `tcsetattr` 写回去，从零构造一个结构体容易漏掉串口需要的默认项。`cfmakeraw` 一口气把终端调成 raw 模式（原始模式），意思是内核不再做任何加工：不回显、不解释控制字符、不按行攒着，字节进来什么样就递给咱们什么样。两个 `cfsetispeed`、`cfsetospeed` 设波特率，`B115200` 就是每秒 115200 位，8N1 的意思是每个字节 8 个数据位、没有校验位、1 个停止位，发送端要设成一样的。`VMIN` 和 `VTIME` 管 read 的脾气：`VMIN=0` 表示 read 不等凑满多少字节，有多少拿多少。`VTIME=0` 表示 read 也不限时，马上返回。两个都是 0 时 read 可能空手而回，所以咱们得有别的办法等数据，poll 就是那个办法，第四节见。

设置生效后，咱们用 stty 从旁边看一眼这对参数确实落上去了：

```text
speed 115200 baud; rows 0; columns 0; line = 0;
intr = ^C; quit = ^\; erase = ^?; kill = ^U; eof = ^D; eol = <undef>;
eol2 = <undef>; swtch = <undef>; start = ^Q; stop = ^S; susp = ^Z; rprnt = ^R;
werase = ^W; lnext = ^V; discard = ^O; min = 0; time = 0;
```

最后那段 `min = 0; time = 0` 就是 `VMIN=0` 和 `VTIME=0` 的显示。头一行 115200 baud 跟咱们设的一致。

参数设对了，还有一个现象您要有预期：一次 write 不等于一次 read。发送端把 6 个字节丢进串口，这 6 个字节在线路上是一个跟着一个走的，接收端的内核收到几个就攒几个，咱们的 read 有多少拿多少，很可能拿到 2 个字节就得回来说话。即使用虚拟串口，一次发送的内容也可能要读好几次。所以接收程序不能抱着"读一次正好一帧"的指望，得有个东西把零散的字节攒起来，攒够一帧才算数。这东西就是帧解析器。

## 从字节流里认出一帧

咱们的帧格式定成固定 6 个字节，定义在 `frame.h`：

| 偏移 | 字段 | 宽度 | 含义 |
| --- | --- | --- | --- |
| 0 到 1 | 帧头 | 2 字节 | `A5 5A` |
| 2 | seq | 1 字节 | 帧序号，发送端从 1 递增 |
| 3 到 4 | value | 2 字节 | 小端 16 位整数，发送端填 seq*10 |
| 5 | check | 1 字节 | 校验，`(seq + value 低字节 + value 高字节) & 0xFF` |

帧头两个字节是给接收端认路用的，咱们把这份格式当地图读。线路上的字节流没有边界，接收端从头到尾只有一件事可做：一个字节一个字节地看，见到 `A5` 就多留个心眼，下一个字节又是 `5A`，才算站在了帧的门口，接下来收满剩下 4 个字节，拿校验字节验一验，对上了就是完整一帧，对不上就把这 6 个字节整个丢掉，从下一个字节重新找帧头。小端的意思是 16 位数的低字节放在前面，seq=20 时 value=200，拆成 `C8 00`，低字节 `C8` 在前。

解析器住在 `frame.c` 里，是个纯函数：喂它一个字节，它返回 0 表示还没凑齐、1 表示解出一帧、-1 表示校验失败。它不碰串口也不碰文件，手上的全部家当就是三个状态：找帧头的第一个字节、找第二个字节、收正文的 4 个字节。半个帧来了，它停在自己的状态上等。两帧连着到，它解完上一帧马上接着找下一帧的帧头。咱们待会用三组实验把这些行为一个一个按出来。

第一组咱们看最顺的。接收端挂着，发送端发 20 帧，每次 write 只发 2 个字节，也就是说一帧要拆成三次 write：

```sh
./serial_rx /dev/pts/0 --timeout 500 &
sleep 0.3
./serial_tx /dev/pts/1 --count 20 --split 2 --delay 10
```

接收端打出来的完整输出在我机器上是这样：

```text
frame seq=1 value=10
frame seq=2 value=20
frame seq=3 value=30
frame seq=4 value=40
frame seq=5 value=50
frame seq=6 value=60
frame seq=7 value=70
frame seq=8 value=80
frame seq=9 value=90
frame seq=10 value=100
frame seq=11 value=110
frame seq=12 value=120
frame seq=13 value=130
frame seq=14 value=140
frame seq=15 value=150
frame seq=16 value=160
frame seq=17 value=170
frame seq=18 value=180
frame seq=19 value=190
frame seq=20 value=200
total=20 ok=20 err=0 partial=0
```

发送端 `value=seq*10`，咱们一眼能对上：seq=20 那帧 value=200。一帧拆成三截发过来，解析器攒齐了才报，序号一个没错位。测试脚本里还有 `--split 1` 和 `--split 3` 的用例，一字节一发和三字节一发，结果相同，这在动手检查里留给您复跑。

第二组咱们看校验出错。发送端加 `--corrupt 3`，把第 3 帧的校验字节改坏一位。线路上的字节一个没少，少的只是那帧数据算出来的校验对不上：

```text
frame seq=1 value=10
frame seq=2 value=20
frame seq=4 value=40
frame seq=5 value=50
frame seq=6 value=60
frame seq=7 value=70
frame seq=8 value=80
frame seq=9 value=90
frame seq=10 value=100
frame seq=11 value=110
frame seq=12 value=120
frame seq=13 value=130
frame seq=14 value=140
frame seq=15 value=150
frame seq=16 value=160
frame seq=17 value=170
frame seq=18 value=180
frame seq=19 value=190
frame seq=20 value=200
total=20 ok=19 err=1 partial=0
```

seq=3 不见了，末尾 `err=1`。您细看 seq=4 还在，这就是解析器"从下一字节重新找帧头"的价值：坏掉的那帧丢掉，后面的帧一帧没受牵连。要是接收端遇到校验错就整套重来，这条线上丢的就不止一帧了。

第三组咱们看半帧。这组发的是 10 帧整加半帧：发送端用 `--count 11 --drop-half`，第 11 帧只发前 3 个字节就退出：

```text
frame seq=1 value=10
frame seq=2 value=20
frame seq=3 value=30
frame seq=4 value=40
frame seq=5 value=50
frame seq=6 value=60
frame seq=7 value=70
frame seq=8 value=80
frame seq=9 value=90
frame seq=10 value=100
total=10 ok=10 err=0 partial=1
```

那半帧一个字也没冒充成完整帧，`partial=1` 是接收端退出时看了一眼解析器：手里还攥着没凑齐的字节，就报一个半帧计数。实际跑起来，半帧多半意味着发送端死在了半路，或者线断了，咱们把这件事报出来，剩下的判断留给用程序的人。

## 用 poll 等数据，而不是空转

现在剩一个问题：read 有多少拿多少，那没有数据的时候呢？`VMIN=0 VTIME=0` 下 read 马上返回，程序要是不管不顾地一遍遍 read，就是空转，处理器被它一个人占满。正经的等法是 poll：您给内核一份名单（哪个文件描述符、等什么事件、最多等多久），内核替您盯着，有数据了或者时间到了才放行：

```c
/* poll 等数据，timeout 毫秒没有数据就返回 0，退出循环。 */
struct pollfd pfd = { .fd = fd, .events = POLLIN };
int ready = poll(&pfd, 1, (int)timeout_ms);
if (ready <= 0)
    break;
n = read(fd, buf, sizeof buf);
```

`pollfd` 里 `events` 填 `POLLIN`，意思是等"可读"。第三个参数 500 就是本文各处用的 `--timeout 500`：500 毫秒没等到数据，poll 返回 0，咱们就当线路上不会再有字了，打印统计退出。等待期间这个进程不占处理器，内核把它挂起，数据来了才唤醒。

空转的版本也在程序里，`--busy` 模式把 poll 换成一遍遍非阻塞 read，专门留着做对比。两种模式各跑同一轮 20 帧，跑完去读 `/proc/<pid>/stat`，里面第 14、15 个字段 utime 和 stime 是这个进程用掉的处理器时间，单位是"拍"（tick），本机每秒 100 拍。我量出来的数字：

| 模式 | utime | stime | 合计 |
| --- | --- | --- | --- |
| poll | 0 拍 | 0 拍 | 0 拍（约 0 ms） |
| --busy | 33 拍 | 104 拍 | 137 拍（约 1370 ms） |

这是本机的一次测量，WSL 2 上，收发前后约 1.3 秒。busy 模式把差不多一个核心烧满了，poll 模式用掉的时间少到统计不出来。换个机器数字会变，咱们看重的那个关系不会变：数据没来的时候，poll 在睡觉，busy 在跑圈。嵌入式那头一般没有别人跟您的程序抢核心，但电池和发热记得这笔时间，能睡就睡。

## 板子那一头怎么发这一帧

发送端在单片机上就是一个把 6 个字节推进 UART 的函数，STM32 HAL 库风格的写法大概这样，请您当示意图读，我没有板子在手边，这段没有实测：

```c
/* 发一帧。seq 和 value 由调用方给。HAL_UART_Transmit 一次发
 * 6 个字节，timeout 给足余量，115200 波特下 6 字节约 0.5 ms。 */
void send_frame(uint8_t seq, uint16_t value)
{
    uint8_t buf[6];
    buf[0] = 0xA5;
    buf[1] = 0x5A;
    buf[2] = seq;
    buf[3] = (uint8_t)(value & 0xFF);        /* 低字节在前，小端 */
    buf[4] = (uint8_t)(value >> 8);
    buf[5] = (uint8_t)(seq + buf[3] + buf[4]);
    HAL_UART_Transmit(&huart1, buf, 6, 100);
}
```

校验字节的算法和 `frame.c` 里组帧的那行完全一致，两边差一位，接收端就把好帧当坏帧丢，这种两边不一致的错误找起来最费眼睛，所以校验算法值得两边共用同一份描述。接线、电平换算和 UART 时钟配置，等您有板子在手边，按您那块板的参考手册来，正文开头那几条核对照做一遍。

做完练习，您用 `kill -TERM "$bridge"` 结束本课手动启动的 socat，再执行 `make test`。脚本会另建一对虚拟串口。

## 动手检查

- [ ] 我用 socat 造了一对虚拟串口，并从它的日志里找到两个 `/dev/pts/N` 路径。
- [ ] 我用 echo 写、cat 读，确认了这对串口一头写另一头能读到。
- [ ] 我能说出 `VMIN=0 VTIME=0` 之后 read 的脾气：有多少拿多少，没有就马上返回。
- [ ] 我发送同一组样本，把每次发送的长度从 6 改到 1，接收端解出的有效帧完全相同。
- [ ] 我跑过 `--corrupt 3`，能指出接收输出里少了哪个序号、`err` 计了几次。
- [ ] 我跑过 `--drop-half`，能说出 `partial=1` 是程序在什么时候、看哪个状态报出来的。
- [ ] 我读了自己机器上 poll 和 `--busy` 两种模式的 utime+stime，能解释差别从哪来。

**作者复做记录**（2026-12-16）：笔者在本机（Arch Linux on WSL 2，内核 6.18.33.2-microsoft-standard-WSL2，gcc 16.2.1，GNU Make 4.4.1，socat 1.8.1.3）编译并运行了 `examples/serial/` 全部程序，`./test.sh` 六个用例全部通过。文中 socat 日志、stty 读数、三组收发输出和占用对比都是当时的原样记录，占用测量用的是读 `/proc/<pid>/stat` 的办法，时钟每秒 100 拍。单片机端的 `send_frame` 没有实测，真实 UART 硬件上的收发留给有板读者。
