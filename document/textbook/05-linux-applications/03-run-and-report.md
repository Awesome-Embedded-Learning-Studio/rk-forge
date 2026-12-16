---
title: 让程序自己运行并报告状态
---

# 让程序自己运行并报告状态

> 前两课里，咱们的程序都是人盯着跑的：敲下去，看完输出，自己退出。这一课咱们换个用法，让一个采集程序在后台自己长期运行：它从串口收帧，一边写日志文件，一边把状态发给另一个程序，断网了等网络恢复再补发，磁盘写满了也不死。
>
> 配套程序在 [`examples/statusd/`](../examples/statusd/README.md)，两个 C 文件加一个测试脚本，都已经写好并通过测试。正文带您把它从头读一遍、跑一遍，每个新概念都有源码片段和真实输出对得上。

[篇目录](index.md) · [入门教材](../index.md)

## 程序和进程：怎么叫停一个正在跑的程序

咱们前面编的 uptime，敲下命令跑一下就退了。这一课的 collector 要一直跑，这就牵出一对需要分开的概念。程序是磁盘上的那个文件，比如编译出来的 collector 本身。进程是这个文件被运行起来以后的那个实例。您敲 `ps aux | grep collector`，看到的那一行就是进程，同一份程序同时跑两遍，磁盘上还是一份程序，进程却有两个。

一直跑的程序得有人能叫停它，Linux 叫停的办法是信号。信号是内核或者别的进程通知它的方式：咱们在终端按 Ctrl-C，内核给进程发的是 2 号信号 SIGINT，`kill -TERM 进程号` 发的是 15 号 SIGTERM。默认动作是终止进程。内核会回收文件描述符，但程序来不及打印统计，也可能丢失还在用户空间缓冲的内容。后面还会遇到第三种：SIGXFSZ，它在文件写过了系统给这个进程设的写入上限时发来，默认动作同样是杀死。

collector 把这些信号接住，收拾完再退。咱们看接信号的处理函数：

```c
static atomic_int g_stop, g_report;
static volatile sig_atomic_t g_file_dead = 0;

static void on_stop_signal(int sig) { (void)sig; g_stop = 1; }
static void on_xfsz(int sig) { (void)sig; g_file_dead = 1; }
```

信号来的时候，程序可能正打印一行文字。咱们不能在处理函数里又调用一次 `printf`，这里只改标志。跨线程的停止和查询标志用 `atomic_int`，在本课的 x86-64 和 ARM64 环境里，读写这种整数不需要额外的锁。主循环看到停止标志后，等接收线程退出，关闭文件和串口，再打印统计：

```c
pthread_join(rx_tid, NULL);
close(log_fd);
if (net_fd >= 0)
    close(net_fd);
close(g_tty_fd);
printf("stats received=%lu logged=%lu sent=%lu resent=%lu "
       "dropped=%lu errors=%lu file_errors=%lu\n",
       st_received, st_logged, st_sent, st_resent, st_dropped,
       st_errors, st_file_errors);
```

最后这行统计就是这一课标题里报告状态的一部分，咱们到后面会看到它的真实输出。SIGXFSZ 被接住以后会发生什么，放到磁盘写满那一节再讲。

## 一边采集一边写文件：线程和它们交换数据的队列

collector 要同时做两件事：盯着串口收帧，把记录写进日志文件再发去网络。用咱们已经会的单循环写法行不行？行，但有代价：读串口要用 poll 等数据，写文件和发网络也可能卡住，两件事在同一个循环里互相拖，串口上的字节就可能积压。

collector 的解法是开线程。线程是同一个进程里的两条执行流，它们共享同一份全局变量，各自跑各自的循环。咱们看 rx 线程的循环，它专门读串口、解帧：

```c
while (!g_stop) {
    struct pollfd pfd = { .fd = g_tty_fd, .events = POLLIN };
    int ready = poll(&pfd, 1, 500);
    if (ready <= 0)
        continue; /* 500 ms 没数据，回头看看要不要停 */
    unsigned char buf[64];
    ssize_t n = read(g_tty_fd, buf, sizeof buf);
    ...
    for (ssize_t i = 0; i < n; i++) {
        int r = frame_feed(&parser, buf[i], &fseq, &value);
        if (r == 1) {
            rec.seq = ++next_seq;
            rec.value = value;
            format_ts(rec.ts, sizeof rec.ts);
            queue_push(&rec);
        } else if (r == -1) {
            st_errors++;
        }
    }
}
```

解帧用的是上一课那套 `frame_feed`，咱们看它解出帧以后交给谁：每收满一帧，rx 线程给记录编上自己的序号 `next_seq`，推进队列。队列就是两边交换数据的地方：

```c
static void queue_push(const struct record *r)
{
    pthread_mutex_lock(&g_q_lock);
    if (g_q_count == g_q_cap) {
        /* 队列满了：丢掉最旧的一条腾位置，并计数。 */
        g_q_head = (g_q_head + 1) % g_q_cap;
        g_q_count--;
        st_dropped++;
    }
    g_queue[(g_q_head + g_q_count) % g_q_cap] = *r;
    g_q_count++;
    pthread_cond_signal(&g_q_cond);
    pthread_mutex_unlock(&g_q_lock);
}
```

两个线程同时碰同一个队列，就有同时改坏的可能，咱们靠两样东西守住它。互斥锁 `pthread_mutex_t` 管这个：谁拿到锁谁才能改，改完解锁，另一个才轮得上。条件变量 `pthread_cond_t` 管另一件事：主线程从队列取记录，队列空的时候它该干嘛？反复空转查一圈什么都没有，纯烧 CPU。`pthread_cond_timedwait` 让它睡着，rx 线程 `pthread_cond_signal` 一喊它就醒，带着超时醒，醒来看看停止标志和重连定时，再决定睡不睡：

```c
pthread_mutex_lock(&g_q_lock);
while (g_q_count == 0 && !g_stop) {
    if (pthread_cond_timedwait(&g_q_cond, &g_q_lock, &deadline) == ETIMEDOUT)
        break;
}
pthread_mutex_unlock(&g_q_lock);
```

那什么时候不需要线程？一件事做完再做下一件、两边不会互相等的时候，一个循环就够了。monitor 就只有一个循环：等连接，收数据，打印。您以后写程序，能讲清楚谁等谁就别开两个线程，锁和条件变量每多一对，就多一处能出错的地方。

## 认识套接字：让两个程序在电脑上对话

现在咱们要让另一个进程也看见采集记录。在网络通信里，IP 地址指明发往哪里，端口帮助系统把数据交给正在监听的程序。程序通过套接字收发数据，在 Linux 里可以用文件描述符操作它。咱们让监控端只监听本机回环地址 `127.0.0.1`，其他电脑连不上这个示例。

板子还没到手的读者，咱们就让 collector 和 monitor 在同一台电脑上对话，用的正是 127.0.0.1。collector 连出去的代码在 net_connect 里，错误分支咱们略去了，只看主干：

```c
int fd = socket(AF_INET, SOCK_STREAM, 0);
struct sockaddr_in addr;
memset(&addr, 0, sizeof addr);
addr.sin_family = AF_INET;
addr.sin_port = htons((unsigned short)port);
inet_pton(AF_INET, host, &addr.sin_addr);
if (connect(fd, (struct sockaddr *)&addr, sizeof addr) != 0) {
    close(fd); /* 连不上不打错误，缓存模式每秒重试一次 */
    return -1;
}
return fd;
```

monitor 那头咱们看，顺序反过来：socket 建套接字，bind 把端口占下，listen 开始等，accept 把上门的连接接进来：

```c
addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
addr.sin_port = htons((unsigned short)port);
bind(fd, (struct sockaddr *)&addr, sizeof addr);
listen(fd, 4);

while (!g_stop) {
    int c = accept(fd, NULL, NULL);
    ...
}
```

串口那头没有板子怎么测？socat 能造一对虚拟串口，写进一个的字节从另一个读得出来，测试脚本 test.sh 就是这么干的。咱们照它的路子在电脑上把整条链路跑一遍：

```sh
cd document/textbook/examples/statusd
make
make -C ../serial serial_tx
work=$(mktemp -d)
socat pty,raw,echo=0,link="$work/rx" pty,raw,echo=0,link="$work/tx" &
bridge=$!
sleep 1
./monitor 18751 >"$work/mon1.log" &
mon=$!
sleep 1
./collector "$work/rx" --port 18751 --log "$work/statusd.log" &
col=$!
sleep 1
../serial/serial_tx "$work/tx" --count 30 --split 6 --delay 5
```

虚拟串口的编号每次都可能变，咱们用 `link` 给两端各取一个固定的名字，`rx` 给接收端，`tx` 给发送端。`$!` 是刚放到后台的进程号，请您留在同一个终端里做后面的练习。`--count 30` 发 30 帧。连接建立时，collector 会打印：

```text
已连接 127.0.0.1:18751
```

monitor 这头咱们收到的每一条长这样：

```text
recv seq=1 ts=2026-12-16 15:51:48 value=10
recv seq=2 ts=2026-12-16 15:51:48 value=20
recv seq=3 ts=2026-12-16 15:51:48 value=30
```

collector 自己写的日志文件 statusd.log 咱们也打开看一眼，同样的内容，少了 recv 前缀：

```text
seq=1 ts=2026-12-16 15:51:48 value=10
seq=2 ts=2026-12-16 15:51:48 value=20
```

### 写这套程序时真实犯过的两个错

笔者把这套程序连起来测的时候，monitor 的日志文件是空的，collector 那边却报告发出去了 50 条。两边对不上，找了半天，问题在 send_record 的格式串：每一行末尾忘了加换行符。monitor 是按换行切行的，一个换行都没有，它就一条也切不出来。修法就是格式串末尾补一个 `\n`，也就是现在源码里这副样子：

```c
int len = snprintf(line, sizeof line,
                   "seq=%lu ts=%s value=%u%s\n", r->seq, r->ts, r->value,
                   resent ? " resent=1" : "");
```

另一个错更隐蔽。collector 和 monitor 连着的时候，笔者按 `kill -TERM` 想停掉 monitor，它不退。原因是 Ctrl-C 或者 TERM 把阻塞在 read 里的信号处理函数插了进来，read 返回 -1，错误码是 EINTR，意思是这次系统调用被信号打断了。内层循环看到 EINTR 就 continue 回去接着读，压根没看停止标志。修法是内层循环开头查 `g_stop`：

```c
for (;;) {
    if (g_stop)
        break;
    ssize_t n = read(c, buf + have, sizeof buf - have);
    if (n < 0) {
        if (errno == EINTR)
            continue;
        break;
    }
    if (n == 0)
        break; /* 对端关了连接，回去等下一个 */
```

这两个错有一个共同点：编译器一声不吭，程序看起来也在跑，只有两边的数据对不上、或者叫不停的时候才露出来。您以后写长期运行的服务，遇到这类对不上的现象，值得顺着数据的来路一段一段查。

## 断网和写满磁盘：给故障留出处理的位置

您用 `wc -l "$work/mon1.log"` 确认收到了 30 行，再停掉监控端。采集程序还在运行，这时咱们再发 20 帧，给它发 `SIGUSR1` 请求一次状态。主线程看到 `g_report` 才打印，所以等一小会儿就能看到结果。

```sh
kill -TERM "$mon"
wait "$mon"
../serial/serial_tx "$work/tx" --count 20 --split 6 --delay 5
sleep 1
kill -USR1 "$col"
sleep 1
```

```text
live received=50 logged=50 pending=20 dropped=0
```

咱们从 `pending=20` 看出还有 20 条等着补发。收到对端的关闭通知时，采集程序还会打印：

```text
监控端断开，进入缓存模式
```

缓存模式里，该发的记录进咱们手里这个叫 pending 的数组，也就是上一节队列的近亲：

```c
static void pending_push(const struct record *r)
{
    if (g_p_count == g_p_cap) {
        /* 缓存也满了：同样丢最旧，队列和缓存共用一个 dropped 计数。 */
        g_p_head = (g_p_head + 1) % g_p_cap;
        g_p_count--;
        st_dropped++;
    }
    g_pending[(g_p_head + g_p_count) % g_p_cap] = *r;
    g_p_count++;
}
```

缓存有上限，默认 64 条，和 `--queue` 参数是同一个数。咱们为什么要给它设上限？断网要是几个小时没人管，缓存无限制地涨，内存就被吃光了。满了就丢最旧的一条，dropped 计数加一，丢了多少，退出时统计里看得见。主循环里还有这么一段，发送以前看一眼对端还在不在：

```c
if (connected && peer_gone(net_fd)) {
    close(net_fd);
    connected = 0;
    fprintf(stderr, "监控端断开，进入缓存模式\n");
}
```

这段是笔者用真实丢过一条记录换来的。头一版没有它：断网以后 collector 往已经死掉的连接发的第一条记录 seq 31，被内核的发送缓冲收下了，统计里算成已发，其实那条丢了，monitor 重连后只补发了 32 到 50。修法是发送以前用 poll 检查对端有没有送来关闭通知，检查到就承认连接断了，那条记录进缓存。不过这一招有管不到的断法：网线被拔那种断开没有关闭通知，poll 查不出来，记录照样可能丢。这是本课没有解决的问题，咱们如实记在这里，等以后讲心跳那一课再来收。

咱们重新启动监控端。采集程序每秒尝试连接一次，恢复后按顺序补发，行尾带 `resent=1`。等第二份记录有 20 行，再正常停止各进程：

```sh
./monitor 18751 >"$work/mon2.log" &
mon=$!
sleep 4
wc -l "$work/mon2.log"
cat "$work/mon2.log"
kill -TERM "$col"
wait "$col"
kill -TERM "$mon" "$bridge"
wait "$mon"
wait "$bridge" || true  # socat 收到 TERM 后可能返回 143
```

您可以对照笔者这份记录的开头和结尾：

```text
recv seq=31 ts=2026-12-16 15:51:49 value=10 resent=1
recv seq=32 ts=2026-12-16 15:51:49 value=20 resent=1
recv seq=49 ts=2026-12-16 15:51:49 value=190 resent=1
recv seq=50 ts=2026-12-16 15:51:49 value=200 resent=1
```

核对补发有没有漏洞，咱们把两份日志的序号拼在一起对。mon1.log 里是 1 到 30，mon2.log 里是 31 到 50，没有缺口，也没有重复。collector 退出时打的统计行和这两个数正好对上：

```text
stats received=50 logged=50 sent=30 resent=20 dropped=0 errors=0 file_errors=0
```

咱们把统计读一遍：received 50 是串口收到的帧数，logged 50 是写进日志文件的行数，sent 加 resent 等于 50，每个收到的记录都有去处。这一轮里各进程的退出码也都是 0：

```text
mon1 rc=0
collector rc=0
mon2 rc=0
ulim collector rc=0
```

您在示例目录执行 `make test`，第二组实验会在 Bash 子进程中用 `ulimit -f 2` 给单个文件设 2048 字节上限。这样咱们能测试写入失败，不必填满磁盘。触及限额时可能只写入一部分，继续超限写入可能收到 SIGXFSZ。磁盘真的空间不足通常报 `ENOSPC`，和限额错误不同。这里短写也算失败：

```c
if (!g_file_dead) {
    char line[128];
    int len = snprintf(line, sizeof line,
                       "seq=%lu ts=%s value=%u\n", r.seq, r.ts, r.value);
    if (write(log_fd, line, (size_t)len) != len) {
        st_file_errors++;
        g_file_dead = 1;
    } else {
        st_logged++;
    }
}
```

这个用例咱们拿到的真实统计是：

```text
stats received=100 logged=51 sent=0 resent=0 dropped=36 errors=0 file_errors=1
```

咱们把每个数都对一遍。received=100，串口那头发了 100 帧，rx 线程全收了。logged=51，写到 2048 字节附近就停了，以后不再试。file_errors=1，写失败只记一次，因为 `g_file_dead` 置 1 以后这个分支整个跳过。sent=0 是因为这一轮压根没起 monitor，记录全进缓存。缓存 64 条装不下 100 条，丢掉最旧的 36 条，dropped=36。错误记录的价值在这里：文件写不进去这件事没有瞒着谁，统计行里明明白白，这次没有运行 monitor，所以不能用这组数据说明网络发送成功。

## 开机自动运行，异常退出再启动一次

咱们已经能从终端启动采集程序。想看开机时谁来启动它，可以做[第四篇的模拟启动实验](../04-build-from-source/05-qemu-system-boot.md)。内核运行 `/init`，它创建虚拟串口，用 `fork` 创建子进程，子进程通过 `execl` 运行采集程序。父进程用 `waitpid` 等待并检查子进程的退出原因。第一次收帧后，实验特意用信号 9 终止这个子进程，父进程只重试一次。

```text
collector: signal 9, restarting once
stats received=1 logged=1 sent=0 resent=0 dropped=0 errors=0 file_errors=0
collector: new sample after restart, clean stop
```

您能从第二个进程的统计里读出，它重新取得了同一个串口，收到一帧并写进了新日志。咱们这回测的是进程退出后的恢复，上一节测的是进程还在、网络连接断了的情况。程序退出时还没发出的内存缓存不会自动恢复。

### 选修：让 systemd 管理用户服务

到这里 collector 还得靠咱们手动敲命令启动，电脑一重启就没人管了。systemd 是很多 Linux 发行版自带的启动管理程序，开机时由它把各个服务拉起来，服务异常退出它还能重新拉。它分系统级和用户级，用户级服务配置放在自己家目录里，不需要管理员权限，适合咱们这种学习用的采集程序。

仓库里备好了单元文件 rk-statusd.service，咱们看它的内容：

```text
[Service]
# 把 /dev/ttyUSB0 换成您的串口，路径换成您机器上 collector 的位置。
# --log 不写时默认 ./statusd.log，服务的工作目录不固定，建议写绝对路径。
ExecStart=/home/你的用户名/rk-forge/document/textbook/examples/statusd/collector /dev/ttyUSB0 --log %h/statusd.log
# 异常退出（退出码非 0 或被信号杀死）时自动拉起；正常 stop 不重启。
Restart=on-failure
RestartSec=3

[Install]
WantedBy=default.target
```

ExecStart 那一行的串口路径和 collector 路径要按您机器上的实际位置改。安装就是把这个文件放进 systemd 用户配置目录，再让它重新读一遍：

```sh
mkdir -p ~/.config/systemd/user/
cp rk-statusd.service ~/.config/systemd/user/
systemctl --user daemon-reload
systemctl --user enable --now rk-statusd
systemctl --user status rk-statusd     # 看运行状态
journalctl --user -u rk-statusd -f     # 跟着看输出
```

`enable --now` 会立即启动服务，并让它随用户管理器的默认目标启动。通常要等您登录，不能由此断言未登录时也在运行。虚拟串口必须事先存在，建议使用稳定的路径。`Restart=on-failure` 配合 `RestartSec=3` 会在异常退出后等待 3 秒再尝试。手动停止服务或遇到本课已处理的文件限额都不会触发重启。您可以用 `systemctl --user show rk-statusd -p MainPID -p NRestarts` 核对进程号和重启次数。练习完用 `systemctl --user disable --now rk-statusd` 停止并取消自动启动。

笔者的 WSL 2 会话连不上 systemd 的用户总线，`systemctl --user` 报 `Failed to connect to user scope bus`。本节模板只做了静态检查，您需要在有用户管理器的环境里验证登录自启和重启次数。

## 动手检查

- [ ] 我能说清程序和进程的分别，并用 ps 指出哪一行输出是 collector 的进程。
- [ ] 我能讲出 SIGINT、SIGTERM、SIGXFSZ 各自怎么触发，以及 collector 接住它们以后各做什么。
- [ ] 我能解释互斥锁和条件变量在 collector 的队列两侧各自防的是哪一种交错。
- [ ] 我能不用板子，用 socat、monitor、collector、serial_tx 在本机把整条链路跑通。
- [ ] 我模拟过断网再恢复，并按序号核对出补发的是 31 到 50、没有重复。
- [ ] 我用 ulimit -f 2 复现过磁盘写满，核对过 logged 停在哪、dropped 是多少、进程有没有死。
- [ ] 我能在 collector 运行时用 SIGUSR1 查询积压条数，再对照补发记录核对结果。
- [ ] 我知道网线被拔那种断开本课查不出来，也知道 systemd 一节还没有运行记录。

**作者复做记录**（2026-12-16）：笔者在 Arch Linux on WSL 2（用户 charliechen，bash 5.3.20，gcc 16.2.1，GNU Make 4.4.1，socat 已装，无 sudo）上跑了 make 和 make test，test.sh 打印 ok，退出码 0，正文贴的输出都来自这一轮运行。systemd 一节因会话连不上用户总线（systemctl --user 报 Failed to connect to user scope bus），替换模板路径后用 `systemd-analyze verify` 做了静态检查，没有用户服务的运行记录。启动和恢复另在 RK3568 模型的 `/init` 中复做。serial_tx 参数的具体含义见上一课，本课没有重新验证。
