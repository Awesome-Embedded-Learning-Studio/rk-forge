---
title: 登录以后，在电脑上做点什么
---

# 登录以后，在电脑上做点什么

> 上一篇咱们隔着一份串口记录，看别人在 `~ #` 后面敲命令。这一课轮到您自己敲。在电脑上开一个终端，把下面的命令一条条输进去，每一条的输出，笔者都在自己这台电脑上跑过，原样贴在这里，连报错也留着。
>
> 练的都是最普通的动作。看看自己在哪个目录，建一个文件再把它找回来，试着读一个不许读的文件，运行一个程序再把它停掉，最后把开机时长存进文件。下一课咱们就写一个 C 程序，读出同一个数。您要是用 Windows，请照着 [WSL 2 环境](../../tutorial/host/00_wsl2.md) 那一课在电脑里装一个 Linux，装好了再回来。

[篇目录](index.md) · [入门教材](../index.md)

## 读懂提示符，试试查看当前目录和命令帮助

咱们从两个词开始。终端是那个黑底白字的窗口程序，它只负责画字和把按键送进去，自己不会执行任何命令。真正接命令的是 shell，它是打开终端时自动启动的一个程序，一直在重复一件事：打印一行提示符，等您敲字，按回车，它读这一行，找到您写的那个程序去运行，程序退出以后它再打印提示符。咱们平时说的命令行，就是终端窗口里 shell 画出来的这块地方。

shell 本身也是一个程序，咱们可以问它在哪：

```text
GUANHAOCHE-NB9R% echo $SHELL
/bin/zsh
```

第一行开头那个 `GUANHAOCHE-NB9R%` 是提示符，后面是笔者敲的命令。从这儿起，代码块里以提示符开头的行是笔者敲的，其余的行都是电脑打出来的。笔者去掉了终端用来控制颜色和光标的不可见字符，文字一个没改。

`$SHELL` 通常保存用户默认的登录 shell 路径。您在 zsh 里又启动 bash，这个值也可能不变。想查当前正在读命令的程序，可以用后面讲的 `ps`。笔者这次用的是 zsh，bash 的提示符和报错措辞会有些不同。

新开的终端里提示符长什么样，是 shell 的另一个变量决定的，叫 `PS1`。咱们看看它的默认值：

```text
GUANHAOCHE-NB9R% echo $PS1
%m%# 
```

在 zsh 里，`%m` 是这台机器的名字，`%#` 通常对普通用户显示百分号，对管理员 root 显示井号。咱们能自己改提示符，所以不能仅凭上一篇的 `~ #` 判断登录身份。要确认身份，您可以用本课后面的 `whoami`。

默认提示符只有机器名，看不出当前目录。zsh 允许咱们自己拼一个，笔者把它改成带用户名和当前目录的样子：

```text
GUANHAOCHE-NB9R% PS1='%n:%~ %# '
charliechen:~ % 
```

`%n` 是用户名，`%~` 是当前目录，家目录缩写成 `~`。按回车以后提示符立刻换了。这一步只对当前这个终端有效，关掉窗口就恢复原样，您改坏了也不用怕。用 bash 的读者不用改，常见发行版给 bash 配的提示符本来就带着用户名、机器名和目录，笔者这台电脑上 bash 的格式是 `[charliechen@GUANHAOCHE-NB9R ~]$`。

提示符里的 `~` 就是当前目录。咱们不靠提示符，直接问系统：

```text
charliechen:~ % pwd
/home/charliechen
```

`pwd` 是 print working directory 的缩写，打印当前工作目录。`/home/charliechen` 是笔者这个用户的家目录，家目录就是登录以后默认待着的目录，`~` 是它的简写。路径里用斜杠分层，最前面的斜杠是根目录，所有目录都挂在它下面，`home` 底下一个用户一个目录。

咱们再看看这个目录里有什么：

```text
charliechen:~ % ls
Awesome-Embedded	   Tutorial_AwesomeQt		 edgecv
BareMetal-Drivers	   Tutorial_FreeRTOS		 engineering_cpp
C-Journey		   Tutorial_cpp_SimpleIniParser  h618_forge
…
```

笔者家目录里东西多，列出来有 49 项，排成三列，这里只贴前三行。`ls` 是 list，不带参数就列当前目录。新装好的系统，家目录多半是空的，`ls` 什么都不打，这只说明目录是空的。很多发行版默认给 `ls` 开了颜色，目录是蓝的、程序是绿的，书里印不出颜色，咱们看字就行。

`ls` 后面可以跟东西。跟一个目录，就列那个目录。跟一个减号开头的选项，就改它干活的方式。命令、选项、文件名之间用空格隔开，这是 Linux 里所有命令的通用写法：命令名在前，参数在后。咱们看 `ls` 自己带的说明：

```text
charliechen:~ % ls --help
Usage: ls [OPTION]... [FILE]...
List information about the FILEs (the current directory by default).
Sort entries alphabetically if none of -cftuvSUX nor --sort is specified.

Mandatory arguments to long options are mandatory for short options too.
  -a, --all
         do not ignore entries starting with .
  -A, --almost-all
         do not list implied . and ..
      --author
         with -l, print the author of each file
…
```

`--help` 几乎每个命令都认，打印一份用法说明然后退出。第一行 `Usage` 告诉咱们写法：`ls`，后面可以跟若干个 `OPTION`，再跟若干个 `FILE`，方括号表示可以不写，省略号表示可以写多个。下面是选项清单，笔者这里是 177 行，您那边的行数随版本变，只贴了开头几条。

`--help` 是程序自带的简短说明，想看详细的得查手册。查手册的命令叫 `man`，有的系统没装它，笔者这台机器上有：

```text
charliechen:~ % command -v man
/usr/sbin/man
```

`command -v` 后面跟一个命令名，装了就打印它的路径，没装就什么都不打。要是您那边什么都不打，这一课靠 `--help` 也够用。装了的话，咱们查一下 `ls` 的手册：

```text
charliechen:~ % man ls
LS(1)                            User Commands                            LS(1)

NAME
     ls - list directory contents

SYNOPSIS
     ls [OPTION]... [FILE]...

DESCRIPTION
     List information about the FILEs (the current directory by default).  Sort
     entries alphabetically if none of -cftuvSUX nor --sort is specified.

     Mandatory arguments to long options are mandatory for short options too.

     -a, --all
            do not ignore entries starting with .

     -A, --almost-all
            do not list implied . and ..

     --author
            with -l, print the author of each file

 Manual page ls(1) line 1 (press h for help or q to quit)
```

`man` 一上来就把整个屏幕占了，用一种叫分页器的程序一屏一屏地给您翻，笔者这里是 `less`。最底下那行是它说的：现在停在第 1 行，按 h 看帮助，按 q 退出。翻页用空格键，看完按 q，屏幕回到原来的样子，提示符又出来了。手册里的内容和 `--help` 大同小异，只是更长。`ls(1)` 里的 1 是手册的章节号，平时用不着管。

## 新建一份文本，换个目录找回来，认识相对路径和绝对路径

下面咱们找一个地方建文件。练习目录放在 `/tmp` 下，这是系统放临时文件的地方，里面的东西不保证重启后还在，这一课的文件用完就不需要了，放这里合适。建目录用 `mkdir`，进去用 `cd`：

```text
charliechen:~ % mkdir /tmp/rk-lesson-01
charliechen:~ % cd /tmp/rk-lesson-01
charliechen:/tmp/rk-lesson-01 % pwd
/tmp/rk-lesson-01
charliechen:/tmp/rk-lesson-01 % ls
charliechen:/tmp/rk-lesson-01 % 
```

`cd` 一执行，提示符里的目录跟着变了，这就是咱们刚才改 `PS1` 的用处。`ls` 什么都不打，因为目录是新的，里面还什么都没有。

咱们往目录里放一份文本。`echo` 是最简单的命令之一，把后面的字原样打一遍。在它后面加一个大于号和一个文件名，字就写进文件，不再往屏幕上打：

```text
charliechen:/tmp/rk-lesson-01 % echo "hello from rk-lesson-01" > note.txt
charliechen:/tmp/rk-lesson-01 % cat note.txt
hello from rk-lesson-01
```

命令本身没有任何输出，因为本来该打到屏幕上的那行字，被 `>` 引到 `note.txt` 里去了。这个大于号叫重定向。`cat` 把文件内容打到屏幕上，咱们看到字确实在里面了。上一篇记录里 `echo c1 >> /persist.log` 用的两个大于号是它的另一种写法，一个大于号是把文件清空再写，两个大于号是接着末尾追加。咱们试试追加：

```text
charliechen:/tmp/rk-lesson-01 % echo "second line" >> note.txt
charliechen:/tmp/rk-lesson-01 % cat note.txt
hello from rk-lesson-01
second line
charliechen:/tmp/rk-lesson-01 % ls
note.txt
```

咱们看到第二行接在第一行后面，第一行没丢。`ls` 现在也列出 `note.txt` 了。

文件建在 `/tmp/rk-lesson-01` 里，咱们换到上一层目录，再把它找回来。`cd ..` 里的两个点表示上一层目录：

```text
charliechen:/tmp/rk-lesson-01 % cd ..
charliechen:/tmp % pwd
/tmp
charliechen:/tmp % ls
rk-lesson-01
charliechen:/tmp % cat rk-lesson-01/note.txt
hello from rk-lesson-01
second line
```

到了 `/tmp`，咱们 `ls` 一下就能看到 `rk-lesson-01`。`cat` 后面写的 `rk-lesson-01/note.txt` 没有以斜杠开头，咱们读它是从当前目录算起的：当前目录 `/tmp` 底下的 `rk-lesson-01` 底下的 `note.txt`。这种从当前目录算起的写法叫相对路径。

咱们再把目录换到别处，用同一串相对路径找找看。`cd` 后面什么都不写，就回到家目录：

```text
charliechen:/tmp % cd
charliechen:~ % pwd
/home/charliechen
charliechen:~ % cat rk-lesson-01/note.txt
cat: rk-lesson-01/note.txt: No such file or directory
charliechen:~ % cat /tmp/rk-lesson-01/note.txt
hello from rk-lesson-01
second line
```

同一条 `cat rk-lesson-01/note.txt`，咱们在 `/tmp` 下找得到，在家目录下就找不到了。报错说 No such file or directory，没有这个文件或者目录，因为它这回是在 `/home/charliechen` 底下找 `rk-lesson-01`，那里没有。换成一斜杠开头的 `/tmp/rk-lesson-01/note.txt`，它就从根目录一路找下来，不管咱们当前在哪个目录都找得到。这种从根目录写全的叫绝对路径。

咱们回头看上一篇的 `/proc/uptime` 和 `/persist.log`，都是以斜杠开头的绝对路径，所以操作员不管在哪个目录下敲都行。

咱们回到练习目录，再把文件挪一挪。`mv` 是 move，既能改名，也能搬地方：

```text
charliechen:~ % cd /tmp/rk-lesson-01
charliechen:/tmp/rk-lesson-01 % mv note.txt hello.txt
charliechen:/tmp/rk-lesson-01 % ls
hello.txt
charliechen:/tmp/rk-lesson-01 % mv hello.txt /tmp/
charliechen:/tmp/rk-lesson-01 % ls
charliechen:/tmp/rk-lesson-01 % ls /tmp
hello.txt  rk-lesson-01
charliechen:/tmp/rk-lesson-01 % mv /tmp/hello.txt .
charliechen:/tmp/rk-lesson-01 % ls
hello.txt
```

咱们看第一次 `mv`，后面跟了两个名字，`note.txt` 改名成 `hello.txt`，还在原地。第二次的第二个名字是 `/tmp/`，一个目录，`hello.txt` 就被搬过去，练习目录空了，`ls /tmp` 能看到它和 `rk-lesson-01` 并排。第三次把它搬回来，目的地写的是一个点。一个点就是咱们所在的当前目录，和 `..` 的两个点正好一对。

## 谁能读写这份文件？从一次权限错误认识用户和文件权限

文件在手里了，咱们问问是谁在操作它：

```text
charliechen:/tmp/rk-lesson-01 % whoami
charliechen
charliechen:/tmp/rk-lesson-01 % id
uid=1000(charliechen) gid=1000(charliechen) groups=1000(charliechen),65534(nobody)
```

`whoami` 报出当前的用户名，`id` 报得更细：用户编号 uid 是 1000，组编号 gid 也是 1000，后面是所在的组。编号是系统给每个用户记的内部号码，名字是给人看的。groups 里那个 65534(nobody) 是笔者这个环境的特殊之处，您那边看到的通常是 wheel 或者 sudo 之类的组名，这一课用不上它。

咱们再看文件这一头。`ls -l` 的 `-l` 是长格式，一行一个文件，把权限、属主、大小、修改时间都列出来：

```text
charliechen:/tmp/rk-lesson-01 % ls -l
total 4
-rw-r--r-- 1 charliechen charliechen 36 Dec 16 13:58 hello.txt
```

咱们一格一格对着看：

| 列 | 这里的值 | 意思 |
| --- | --- | --- |
| 第一列 | `-rw-r--r--` | 文件类型和权限，下面细说 |
| 第二列 | `1` | 有几个名字指向它，普通文件就是 1 |
| 第三列 | `charliechen` | 属主，谁拥有它 |
| 第四列 | `charliechen` | 属组，拥有它的用户组 |
| 第五列 | `36` | 大小，字节 |
| 第六列 | `Dec 16 13:58` | 最后修改时间 |
| 第七列 | `hello.txt` | 文件名 |

`total 4` 是这一目录占的磁盘块数，这一课咱们不管它。36 字节咱们可以对一下，`hello from rk-lesson-01` 是 23 个字符加一个换行，`second line` 是 11 个字符加一个换行，一共 36。

`-rw-r--r--` 十个字符要分开读。咱们看第一位，它是类型，横线是普通文件，目录的话是 `d`。后面九位三位一组：头三位 `rw-` 是属主的权限，能读能写不能执行。中间三位 `r--` 是同组用户的权限，只能读。最后三位 `r--` 是其他所有人的权限，也只能读。`r` 是 read，`w` 是 write，`x` 是 execute，横线就是没有。

咱们把权限全部拿掉，看会怎样。改权限的命令叫 `chmod`，后面跟三位 0 到 7 的数，每一位对应一组，4 算读，2 算写，1 算执行，加起来。`644` 就是属主 4 加 2 能读能写，组和其他人都是 4 只读。全写成 0 就是什么都不许：

```text
charliechen:/tmp/rk-lesson-01 % chmod 000 hello.txt
charliechen:/tmp/rk-lesson-01 % ls -l
total 4
---------- 1 charliechen charliechen 36 Dec 16 13:58 hello.txt
charliechen:/tmp/rk-lesson-01 % cat hello.txt
cat: hello.txt: Permission denied
charliechen:/tmp/rk-lesson-01 % echo "third line" >> hello.txt
zsh: permission denied: hello.txt
```

十位全成了横线。这回咱们 `cat` 读不出来了，报 `Permission denied`，权限不够。读不行，写也不行，咱们往里追加第三行的 `echo` 被挡了回来，报的是 `zsh: permission denied: hello.txt`。这条报错是 shell 打的，因为重定向是 shell 干的活，它还没来得及启动 `echo` 就发现文件写不进去。bash 的措辞不一样，是 `bash: hello.txt: Permission denied`，意思相同。

咱们是文件的属主，有权改它的权限，但这次拿掉读写权限后，普通用户自己也读不了了。具有特殊权限的进程可以绕过这项检查。您用普通用户做练习即可，不需要管理员身份。

咱们把权限放回去：

```text
charliechen:/tmp/rk-lesson-01 % chmod 644 hello.txt
charliechen:/tmp/rk-lesson-01 % cat hello.txt
hello from rk-lesson-01
second line
charliechen:/tmp/rk-lesson-01 % ls -l
total 4
-rw-r--r-- 1 charliechen charliechen 36 Dec 16 13:58 hello.txt
```

文件回来了，咱们看到内容还是两行，第三行没有写进去，被拒绝的那次没有留下半个字。`ls -l` 的第一列恢复成 `-rw-r--r--`，大小还是 36。

## 运行一个程序再停掉它，看看进程和单片机主循环有什么不同

到这里咱们敲的命令，除了看手册那一次，都是一敲就回来的。下面跑一个会一直占着终端的程序。`sleep` 后面跟秒数，它就等那么久再退出。咱们让它等 300 秒，也就是五分钟：

```text
charliechen:/tmp/rk-lesson-01 % sleep 300
^C
charliechen:/tmp/rk-lesson-01 % 
```

敲下去以后，shell 在等 `sleep` 退出。笔者没有等五分钟，按了 Ctrl-C。`^C` 是终端的回显。默认设置下，终端会给前台进程组发中断信号。`sleep` 收到就退出了，咱们自己写的程序也可以选择处理这个信号。

程序是怎么停的，shell 记着，咱们可以用 `$?` 问：

```text
charliechen:/tmp/rk-lesson-01 % echo $?
130
```

`$?` 存的是上一条命令的退出状态，正常结束是 0。130 是 128 加 2，128 表示程序是被信号杀掉的，2 是信号的编号，信号是内核通知程序的一种方式，内核就是 Linux 本体，Ctrl-C 发的就是 2 号。您在单片机上写的 `delay_ms()`，一旦进了那个空循环，通常没有谁能在半路把它叫停，只能等它数完。这里不一样，程序等它的，按键一按，内核直接让 `sleep` 收到信号退出。

Ctrl-C 是停掉一个程序的办法。还有一种是让程序到后台去，终端还给咱们，shell 不等它。在命令末尾加一个 `&` 就行：

```text
charliechen:/tmp/rk-lesson-01 % sleep 300 &
[1] 48
charliechen:/tmp/rk-lesson-01 % jobs
[1]  + running    sleep 300
charliechen:/tmp/rk-lesson-01 % echo $$
4
charliechen:/tmp/rk-lesson-01 % ps
    PID TTY          TIME CMD
      4 pts/0    00:00:00 zsh
     48 pts/0    00:00:00 sleep
     49 pts/0    00:00:00 ps
```

`[1] 48` 是 shell 的回话，1 是它给这个后台任务编的号，48 是系统给 `sleep` 这个进程编的号，叫 PID。提示符紧跟着就回来了，`sleep` 在后台跑，咱们还能接着敲命令。`jobs` 列出这个 shell 知道的后台任务，1 号正在 running。`$$` 是 shell 自己的 PID，4。`ps` 列出当前终端上的进程：zsh 是 4 号，和 `$$` 对得上。sleep 是 48 号，和 `[1]` 右边的 48 对得上。ps 自己也在表里，它列别人的时候自己也是一个进程。笔者的编号只有一位数两位数，是因为笔者在一个刚启动的隔离环境里跑的，您那边多半是几百上千的数，别在意具体数字。

咱们停一下，看看这张表和单片机差在哪。单片机里，`main()` 通常是唯一的程序，`while(1)` 一转起来，处理器就全归它了，想同时干别的得靠自己在中断里切换。这里不一样，`ps` 列出来的三个都是进程，进程是操作系统眼里一个个独立的程序，各自有自己的编号，彼此不知道对方在干什么。安排哪个进程什么时候用处理器，是内核的活，`sleep` 反正在等着，几乎不占处理器。`TIME` 那一列按整秒显示进程累计用掉的处理器时间，显示 0 也可能是用时不足一秒。zsh 在这里也是一个进程，和 `sleep` 平起平坐，它之所以一直在，是因为它没退出，一直在等下一行命令。

后台的 `sleep` 还在等，不等它了，咱们把它杀掉。`kill` 后面跟百分号加任务号，就是 `jobs` 里方括号中的那个 1：

```text
charliechen:/tmp/rk-lesson-01 % kill %1
charliechen:/tmp/rk-lesson-01 % 
[1]  + terminated  sleep 300
charliechen:/tmp/rk-lesson-01 % jobs
charliechen:/tmp/rk-lesson-01 % ps
    PID TTY          TIME CMD
      4 pts/0    00:00:00 zsh
     50 pts/0    00:00:00 ps
```

提示符回来以后隔了一拍，zsh 补了一句 `[1]  + terminated  sleep 300`，1 号任务已经终止，又打了一遍提示符。`jobs` 这回什么都不列。`ps` 里 `sleep` 不在了，zsh 还是 4 号，杀掉一个程序，shell 一点事没有。bash 用户看到的措辞不一样，笔者在 bash 里跑同样的几条，`jobs` 打的是 `[1]+  Running                    sleep 300 &`，杀掉以后补的那句是 `[1]+  Terminated                 sleep 300`，Ctrl-C 以后 `echo $?` 同样是 130。

再看一眼上一篇的 `~ # reboot -f`，板子上那个 `#` 后面是一个 shell 在等，和咱们这里的 zsh 是同一种东西，但单看提示符还不能确认身份。咱们以后在板子上跑自己写的程序，也是这个 shell 去启动它。

## 系统开机多久了？读出内核提供的运行时间，把结果保存到文件

上一篇记录里的 `c2-300.87` 是从 `/proc/uptime` 读出来的。咱们在自己电脑上读同一个文件：

```text
charliechen:/tmp/rk-lesson-01 % cat /proc/uptime
150593.08 2991219.59
charliechen:/tmp/rk-lesson-01 % ls -l /proc/uptime
-r--r--r-- 1 nobody nobody 0 Dec 16 13:58 /proc/uptime
```

两个数的单位都是秒。第一列 150593.08 约合 41.8 小时。笔者用的是 WSL 2，这个数反映里面那套 Linux 的运行时间，不能据此判断 Windows 电脑多久没关机。咱们再保存两次读数，看看第二列为什么大这么多。

下面那行 `ls -l` 有点怪，文件大小是 0，属主显示 nobody。大小是 0 却读得出数，是因为 `/proc` 是内核在内存里搭出来的一套文件，磁盘上没有它，您一读，内核现算一份给您。这类文件叫虚拟文件，`uptime` 只是其中一个，`/proc` 底下这样的文件有几十个，记着系统各个方面的状态。属主显示 nobody 是笔者这个环境把 root 映射成了 nobody 的缘故，您那边通常显示 root，`r--r--r--` 说明所有人只能读。

咱们可以拿第一列和上一篇的内核消息时间对照。两者都可以帮助估计开机经过了多久，但 `/proc/uptime` 包含休眠时间，内核日志的时间戳未必包含。板子上那个数小，是因为板子刚开机 43 秒。咱们电脑上这个大，是因为电脑开机久了。数字本身多大没关系，咱们关心的是它在长。咱们把两次读数存下来比较，存的办法就是刚才的重定向。读一次存进一个文件，等 5 秒，再读一次存进另一个：

```text
charliechen:/tmp/rk-lesson-01 % cat /proc/uptime > uptime-1.txt
charliechen:/tmp/rk-lesson-01 % sleep 5
charliechen:/tmp/rk-lesson-01 % cat /proc/uptime > uptime-2.txt
charliechen:/tmp/rk-lesson-01 % cat uptime-1.txt uptime-2.txt
150594.38 2991245.28
150602.25 2991398.84
```

`cat` 后面跟了两个文件名，它就一个接一个打出来，第一行是 `uptime-1.txt`，第二行是 `uptime-2.txt`。第一列从 150594.38 到 150602.25，长了 7.87 秒。中间只有一条 `sleep 5`，多出来的两秒多是笔者敲命令的时间。

第二个数从 2991245.28 到 2991398.84，长了 153 秒多。咱们只过了 7.87 秒，它怎么长出 153 秒？因为它是把每个处理器的空闲时间加在一起的。这台机器有几个处理器，咱们问一下：

```text
charliechen:/tmp/rk-lesson-01 % nproc
20
```

`nproc` 报处理器个数，20 个。咱们可以这么算，20 个处理器各自空闲的时间加在一起，7.87 秒就能攒出 150 多秒。man 手册里 `proc_uptime(5)` 那一页对第二个数的说法是 amount of time spent in the idle process，空闲进程花掉的时间，和咱们算出来的对得上。

两个文件咱们还能让 `diff` 替咱们比：

```text
charliechen:/tmp/rk-lesson-01 % diff uptime-1.txt uptime-2.txt
1c1
< 150594.38 2991245.28
---
> 150602.25 2991398.84
```

`diff` 比较两个文件，把不一样的地方列出来。`1c1` 说第一个文件的第 1 行换成了第二个文件的第 1 行，`<` 开头的是第一个文件里的，`>` 开头的是第二个文件里的。两行只有数字不同，这正是咱们想要的。

咱们最后再读一次：

```text
charliechen:/tmp/rk-lesson-01 % cat /proc/uptime
150605.37 2991460.16
```

150605.37，比存进 `uptime-2.txt` 的 150602.25 又大了三秒多。下一篇咱们写的程序就是读这个数，把它换成几时几分几秒。在板子上这个数从零开始，每次重启都归零，上一篇那个 300.87 和 52.82 的所谓时间倒流，就是这么来的。

## 动手检查

- [ ] 我能从提示符里读出用户名和当前目录，知道 `%` 或者 `$` 后面才是我敲字的地方。
- [ ] 我在 `/tmp` 和家目录各敲一次 `cat rk-lesson-01/hello.txt`（第 2 节里它还叫 note.txt，后来改了名），一个打得出内容，一个报 No such file or directory，我能说出为什么。
- [ ] 我用 `chmod 000` 把文件权限全部拿掉，看到 `cat: hello.txt: Permission denied`，再用 `chmod 644` 恢复，文件内容没有变。
- [ ] 我用 Ctrl-C 停掉一个 `sleep 300`，`echo $?` 打出 130，我能说出 130 是怎么凑出来的。
- [ ] 我把 `sleep 300 &` 放到后台，用 `jobs` 或者 `ps` 找到它，再用 `kill %1` 结束它，shell 还在。
- [ ] 我独立地把 `/proc/uptime` 读了两次，分别存进两个文件，用 `cat` 或者 `diff` 对比，能指出第一列在增长，并说出增长了多少秒。
- [ ] 我知道 root 能不能读 000 权限的文件这一课没有验证，`/tmp` 里的东西重启后还在不在也没有验证。

**作者复做记录**（2026-12-16）：笔者在 Arch Linux 上跑的正文全部命令，这台电脑是 WSL 2 里的安装，内核 `6.18.33.2-microsoft-standard-WSL2`，机器名 `GUANHAOCHE-NB9R`。会话用 `zsh 5.9.2` 以 `zsh -f` 启动，不读配置文件，从家目录开始逐条敲，13:58 前后跑完。输出原样贴出，只去掉了终端控制颜色和光标的不可见字符。工具版本：GNU coreutils 9.12（ls、cat、chmod、sleep、mkdir）、man-db 2.13.3、procps-ng 4.0.7、diffutils 3.12、less 710。运行工具的沙箱给会话注入了 `PAGER=cat` 和 `LANG=en_US.UTF-8`，笔者把它们换回了系统自己 `/etc/man_db.conf` 里的 less 和 `/etc/locale.conf` 里的 `C.UTF-8`，这样 `man ls` 才走分页器，也不出 locale 的警告。bash 的几句措辞，提示符、`bash: hello.txt: Permission denied`、`[1]+  Running`、`[1]+  Terminated` 和 130，在 `bash 5.3.20` 的 `--norc` 会话里单独验证过。家目录在笔者的沙箱里只读，练习目录放在了 `/tmp/rk-lesson-01`，跑完 `rm -r` 删掉了。没做的：没有用 root 读 000 权限的文件，这台电脑上没有 sudo。没有验证 `/tmp` 重启后是否清空。`ls --help` 是 177 行，正文只贴了开头，家目录 `ls` 是 49 项，正文只贴了前三行。

## 下一步

下一课咱们在电脑上[编译第一个 C 程序](02-compile-on-pc.md)。这一课敲的 `cd`、`>`、`cat` 都还会用，`/proc/uptime` 的第一列就是要读的数。
