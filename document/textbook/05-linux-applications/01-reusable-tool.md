---
title: 把小工具改成能反复使用的程序
---

# 把小工具改成能反复使用的程序

> 上一篇咱们写出了第一个 Linux 程序：读 `/proc/uptime`，把开机秒数换算成天、时、分、秒。它能跑，但读完这篇您会承认它简陋：读文件和换算挤在同一个文件里，换一个输入文件只有 `UPTIME_FILE` 这个测试用的环境变量一条后门，没有正式的命令行参数。
>
> 这一课咱们把这个小工具改造成一个像样的程序。它学会接受命令行参数，学会换输入文件，读坏了会说明原因。代码也拆成几个源文件，各管一件事。咱们还会请出调试器，跟着一次程序崩溃、一次系统调用失败和一次算错的输出走一遍。

[篇目录](index.md) · [入门教材](../index.md)

## 上一篇的工具，缺了什么

咱们把上一篇的 `uptime.c` 摆出来看一眼，它的问题不在写法，在结构。整个程序只有一个文件：读文件的代码、判断数字对不对的代码、换算时间的代码，全挤在 `main` 周围。要读的文件路径是一个宏定义，换文件只有 `UPTIME_FILE` 这个环境变量一条测试用的后门，没有正式的参数。可第二遍要用同样逻辑的时候，问题就来了：换算时间的代码在别的程序里用不上，因为它们粘在一起。

这一课改造完的程序叫 `uptool`，配套源码放在 [`document/textbook/examples/uptool/`](../examples/uptool/README.md)。咱们按改造的顺序走：给它加命令行参数，把读文件和换算分别放到两个源文件里，然后用调试器看看程序出错时有哪几种不同的坏法。改造前的行为是对照物：`./uptime 3661` 输出 `1 时 1 分 1 秒`，改造后的 `./uptool 3661` 输出一模一样，变的只是里子。

## 给程序加命令行参数

您在终端里敲过的每一条命令，后面都可以跟东西。`cat file.txt` 里的 `file.txt` 就是命令行参数：程序启动时，操作系统把命令行拆好，通过 `main` 函数的两个参数递给它。咱们以前写的 `int main(void)` 表示不关心参数。想接参数，就得写成 `int main(int argc, char *argv[])`。`argc` 是参数个数，`argv` 是字符串数组，`argv[0]` 是程序自己的名字，从 `argv[1]` 起才是您敲的参数。

`uptool` 的用法有四种。不带参数时读 `/proc/uptime`。给一个数字时直接换算这个数，不读文件。`--file 路径` 读指定文件的第一列。`--raw` 换一种读法，下面单独讲。咱们看它解析参数的办法：遍历 `argv` 逐个比对，没有需要背的东西。

```sh
$ ./uptool 3661
1 时 1 分 1 秒
$ ./uptool 93784
1 天 2 时 3 分 4 秒
```

数字和文件两种输入都接了，坏数据就有了两条进门的路，咱们得两条都拦。程序读到的东西不对时，往标准错误打印一条说明，然后返回退出码 1。退出码是程序结束时报给操作系统的数，0 表示顺利，非 0 表示出了问题，shell 里的 `$?` 就存着它。坏数据各有各的话：

```sh
$ ./uptool abc ; echo 退出码 $?
第一列不是数字：abc
退出码 1
$ ./uptool --file /no/such/file ; echo 退出码 $?
打不开 /no/such/file：No such file or directory
退出码 1
```

空文件和首列带杂质也各有提示，完整用例在 [`test.sh`](../examples/uptool/test.sh) 里。咱们费这点笔墨的理由很实际：程序出问题时，您半年后回头看日志，靠的就是这一句话。`打不开 /no/such/file：No such file or directory` 里，前半段是咱们自己写的，后半段从哪儿来，读到调试器那一节您会亲眼看到它的出处。

## 文件描述符：两种读文件的接口

读文件这一步，`uptool` 准备了两个版本。事情要从文件描述符说起，咱们把两个版本都过一遍。

咱们在 Linux 里打开一个文件，内核会回给我们一个整数，这个整数就叫文件描述符。此后读写这个文件，都用这个数字指代它。0、1、2 这三个号码是每个程序一启动就有的，分别接键盘、接屏幕、接错误输出，咱们调用 `printf` 时实际上就是在往 1 号描述符写字。您新打开一个文件，内核把 3 发给您，再开一个就是 4，编号就这么排下去。它是个数字而已，别的什么都不是，但咱们得认得它，因为系统调用的接口全部围着它转。

咱们再往下看一层，C 标准库把文件描述符包了一层。`fopen` 返回的不是整数，是一个 `FILE *` 指针，`fgets` 从里面拿一行文本，它会自己处理缓冲。Linux 系统调用是底下那层，`open` 返回文件描述符，`read` 每次读一块字节，`close` 释放号码。两个版本的实际代码都放在 [`uptime_read.c`](../examples/uptool/uptime_read.c) 里，同一个任务各写了一遍。

版本一用 `fopen` 和 `fgets`。`fgets` 宣称"给我读一行"，可文件里的数据是被内核分批交给程序的，凭什么它敢说读回来的一定是完整一行？答案是它替咱们做了循环。下面版本二把这件事摊开给大家看。

`read` 这个系统调用，一次调用带回的字节数由内核当场决定，可能是一整块，可能只有几个字节，咱们不能假设一次就拿到想要的所有内容。`uptool --raw` 走的就是 `open` 加 `read` 循环的版本，专门处理一行分几次到达的情况：每次 `read` 带回几个字节就存下几个，直到碰上换行符或文件结束才收手。

这个"一行分几次到"不是笔者吓唬人，测试里真有这个场景。咱们建一根管道（用 `mkfifo` 命令创建，类型叫 fifo，数据从写入端进去，按到达的顺序从读取端出来），让写入端隔一秒分两次写字节，模拟数据慢慢到达的情形：

```sh
$ mkfifo pipe
$ ( exec 3> pipe; printf '36' >&3; sleep 1; printf '61.00 1.00\n' >&3 ) &
$ ./uptool --raw --file pipe
读到：3661.00 1.00
1 时 1 分 1 秒
```

咱们逐句读这段输出。写入端写完 `36` 就停了一秒，程序这一秒里卡在 `read` 上等数据，不是空转。等第二段 `61.00 1.00\n` 到了，循环把它接在 `36` 后面，拼出完整一行 `3661.00 1.00`，换算照常。假如程序只 `read` 一次就跑去解析，它拿到的就是 `36` 这两个字符，答案就错成 `36 秒`。等待、拼接，这两件事都是循环做的，这就是系统调用版本比标准库版本啰嗦的地方，也是它透明的地方。

## 把换算和读取分开，用结构体保存一次采样

咱们用一个结构体保存一次采样，把读到的原文和解析出的秒数放在一起。换算函数只用秒数，不必知道原文从哪里来。

```c
/* 一次采样：raw 是文件里读到的原文（已去掉行尾换行），seconds 是换算结果。 */
struct uptime_sample {
    char raw[128];
    double seconds;
};
```

读取函数只负责往 `raw` 里填原文，解析和换算是后面的事。换算代码单独住在 `duration.c` 里，它只认识"秒数进，天时分秒出"，不知道文件是什么。这样一来，哪天咱们想换一个数据来源，比如从串口收数字再换算，`duration.c` 一行都不用动。

```c
struct duration {
    long days;
    long hours;
    long minutes;
    long seconds;
};

void duration_from_seconds(double seconds, struct duration *out);
void duration_print(const struct duration *d);
```

文件一多，编译命令就长了。一个源文件时咱们敲 `gcc -o uptime uptime.c` 就完事。现在有 `uptool.c`、`uptime_read.c`、`duration.c` 三个文件，加上头文件依赖和测试，每次手敲一遍既容易漏又容易错。Make 就是替咱们记这些命令的工具：咱们在 `Makefile` 里写清楚"哪个文件由哪些文件生成、用什么命令生成"，以后只敲 `make`，它自己比对文件的修改时间，该重编哪个就编哪个。

```sh
$ make
cc -Wall -Wextra -std=c11 -O2 -c -o uptool.o uptool.c
cc -Wall -Wextra -std=c11 -O2 -c -o uptime_read.o uptime_read.c
cc -Wall -Wextra -std=c11 -O2 -c -o duration.o duration.c
cc -Wall -Wextra -std=c11 -O2 -o uptool uptool.o uptime_read.o duration.o
```

`.c` 文件各自编译成 `.o` 目标文件，这是只编译不链接的产物，最后一条命令把它们链接成一个可执行程序。改了 `duration.c` 之后再敲 `make`，您会看到只有 `duration.o` 和链接那两行重新执行，别的源文件没动就不重编，文件多了以后这能省下大把时间。`make test` 跑 [`test.sh`](../examples/uptool/test.sh) 的 16 个用例，每个用例都比较退出码、标准输出和标准错误三样，改完代码跑一遍，坏没坏它说了算。

两个读文件的版本留在一个程序里，您可能会问留一份够不够。笔者留两份是有意的。标准库版本是您以后写程序时会用到的正常写法，简短省事。系统调用版本是给这一课当教具的：不把它写出来，"一次 `read` 读不完一行"就只是别人告诉您的一句话，您看不见等待发生在哪一行，也看不见两段字节在哪里被接上。等您把两种都写过一遍，以后再遇到 `read` 返回值比要读的字节数小的情况，脑子里就有画面了。

## 用调试器跟一次错误

程序坏了有好几种坏法，咱们以前只会一种排查手段：往代码里加 `printf` 把值打出来。调试器 gdb 是专门干这件事的程序，它能让咱们的程序在指定的某一行停下来，看变量，再一行一行往下走。这一节咱们在电脑上用 GDB 18.1 真跑三种坏法。给 gdb 用的程序要用 `-g` 选项编译，它把源码行号和变量名记进可执行文件，调试器才能对上号。

### 坏法一：程序崩溃

崩溃是程序收到了它接不住的信号，最常见的是段错误（segmentation fault），意思是它访问了不该访问的内存。咱们写一个十行的临时程序，故意解引用空指针，也就是去读一个不指向任何地方的指针：

```c
/* 临时教学程序：故意对空指针解引用，给 gdb 看段错误用。 */
#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    FILE *fp = NULL;
    int c;

    printf("马上要读一个空指针\n");
    c = fgetc(fp);
    printf("读到了 %d\n", c);
    return 0;
}
```

不用调试器直接跑，您只能看到一句 `Segmentation fault`，程序死在哪儿一点线索没有。放进 gdb 里：

```text
$ gdb -q ./crash_demo
(gdb) run
Program received signal SIGSEGV, Segmentation fault.
0x00007ffff7c8b394 in getc () from /usr/lib/libc.so.6
(gdb) backtrace
#0  0x00007ffff7c8b394 in getc () from /usr/lib/libc.so.6
#1  0x0000555555555184 in main () at crash_demo.c:11
(gdb) quit
```

`run` 让程序跑起来，崩的那一下 gdb 把它接住停住。`backtrace` 把函数调用链从崩溃点往外列：第 0 层是崩溃发生的 `getc`，第 1 层告诉咱们是 `main` 在 `crash_demo.c` 第 11 行调的它。咱们自己的代码没有崩在里面，崩在被调用的库里，可调用链一摆出来，责任在谁的哪一行就清楚了。

### 坏法二：系统调用失败

第二种坏法不崩，程序只是返回失败。上一节那个 `打不开 …：No such file or directory` 的后半句，现在咱们去它的出生地看看。在 `fopen` 返回 NULL 之后的那一行设断点，断点是程序跑到某一行就自动停下：

```text
$ gcc -g -O0 -o uptool-dbg uptool.c uptime_read.c duration.c
$ gdb -q ./uptool-dbg
(gdb) break uptime_read.c:50
Breakpoint 1 at 0x17ab: file uptime_read.c, line 50.
(gdb) run --file /no/such/file
Breakpoint 1, uptime_read_stdio (path=0x7fffffffda01 "/no/such/file",
    sample=0x7fffffffd470) at uptime_read.c:50
50	    if (fp == NULL) {
(gdb) print fp
$1 = (FILE *) 0x0
(gdb) print (int) errno
$2 = 2
(gdb) call (char *) strerror ((int) errno)
$3 = 0x7ffff7db9e66 "No such file or directory"
```

`print fp` 显示 `0x0`，空指针，`fopen` 确实失败了。失败的具体原因记在一个叫 `errno` 的全局变量里，系统调用失败时往里写一个编号，2 号代表"文件或目录不存在"。`strerror` 把编号翻译成人话，gdb 的 `call` 能当场调用程序里的函数，咱们要的那半句话就这么调出来了，和程序自己打到标准错误上的一字不差。这就是给错误信息带上 `strerror(errno)` 的价值：编号是内核给的，翻译是现成的，咱们没编任何一句话。

### 坏法三：输出不对

程序正常退出，答案也可能不对。咱们在 `uptool` 示例目录里复制一份换算代码，只把小时除数改成 `360`。`-I.` 让编译器到当前目录找头文件。

```sh
sed 's@/ 3600;@/ 360;@' duration.c > duration-bug.c
gcc -I. -g -O0 uptool.c uptime_read.c duration-bug.c -o uptool-bug
gdb -q ./uptool-bug
```

咱们在第 13 行停住。调试器列出的是接下来要执行的语句，所以敲一次 `next`，等它停到第 14 行再读小时数。下面只摘录停下来的源码行和变量值：

```text
(gdb) break duration-bug.c:13
(gdb) run 3661
13	    out->hours = (total % 86400) / 360;
(gdb) next
14	    out->minutes = (total % 3600) / 60;
(gdb) print out->hours
$1 = 10
(gdb) next
15	    out->seconds = total % 60;
(gdb) print out->minutes
$2 = 1
(gdb) continue
10 时 1 分 1 秒
```

咱们还没走到打印函数，`hours` 就已经是 10 了。3661 除以 360 取整数部分正好是 10，除以 3600 才是 1。您用 `quit` 退出调试器，换回原来的 `duration.c` 编译，运行 `./uptool 3661` 核对结果。

三种坏法对应三种排查入口：崩溃看 `backtrace` 找调用链，失败看返回值加 `errno` 看原因，算错看断点和变量看过程。咱们以后在板子上遇到问题，还是这三样，只是工具换成交叉调试的那套。

最后交代一句这一课没做的事。`uptool` 还没在真正的开发板上运行过，它用的都是 C 标准库和 POSIX 接口，交叉编译过去以后理论上能跑，但理论不算数，得拿到板子上验证。有板子的读者可以沿着上一篇的交叉编译命令把 `uptool` 编一份 ARM 版，喂同样的样本，对照输出。验证方法咱们在下面的动手检查里列好了。

## 动手检查

这一课的检查用一组样本就够了：一个正常样本、一个空白样本、一个损坏样本，三种都要亲手喂给程序看结果。板上那半句留给有板子的读者：把同一组样本带到板上再测一遍，核对结果和电脑上是否一致，这半步要用到交叉编译，咱们在板子的课程里接。

- [ ] 我能给 `uptool` 喂一个数字参数、一个 `--file` 路径和一个不存在的路径，并说出三种情况下退出码各是多少。
- [ ] 我能说出文件描述符是一个整数，并且找出 0、1、2 号分别连着什么。
- [ ] 我能解释 fifo 那个用例里，程序为什么等了一秒还答得对，只 `read` 一次的程序会错在哪。
- [ ] 我能画出 `uptool.c`、`uptime_read.c`、`duration.c` 三个文件各管什么，并说出改了 `duration.c` 之后 `make` 会重编哪几个文件。
- [ ] 我在 gdb 里走过一次崩溃、一次系统调用失败和一次算错的输出，并说清三种坏法各用什么命令入口。
- [ ] 我用正常、空白、损坏三个样本各测了一次程序，损坏样本又分了空文件和坏首列两种。
- [ ] 我把临时改坏的换算代码改回了原样，重跑 `make test` 确认 16 个用例全过。

**作者复做记录**（2026-12-16）：笔者在 x86_64 电脑（WSL 2，内核 6.18.33）上复做了本课全部命令。编译用 GCC 16.2.1，Make 是 GNU Make 4.4.1，调试器是 GDB 18.1。`make test` 16 个用例全部通过，fifo 分两次写入的用例在本机验证了 `read` 循环的等待和拼接。gdb 三个会话都按正文命令重跑过，地址一栏各台电脑不一样，您跑出来的数值和文中不同是正常的，行号和变量名才是对不上的信号。板上复做没有做，这半步等交叉编译那一课。
