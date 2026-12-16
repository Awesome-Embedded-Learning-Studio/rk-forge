---
title: 在电脑上编译第一份 C 程序
---

# 在电脑上编译第一份 C 程序

> 这一课全在电脑上做，用不着开发板。咱们从敲一行命令开始，在终端里写出一份七行的 C 程序，编译它、运行它，再故意删掉一个分号，看 gcc 打出来的第一条报错长什么样。然后咱们从课程仓库里取回一份一百行的程序，改一行输出文字，请 Git 告诉咱们自己改了什么。
>
> 您在暂时无板那一课的串口记录里见过 `c2-300.87`，这一课咱们自己读一遍。`300.87` 来自 `/proc/uptime` 的第一列，这一课的程序把它换算成时、分、秒。给它 3661 秒，它要打回 1 时 1 分 1 秒，咱们会把这个数亲手核对一遍。

[篇目录](index.md) · [入门教材](../index.md)

## 检查电脑上有没有编译器

这一课要用到 gcc、Git 和 make。gcc 把 C 代码翻译成电脑能执行的指令，Git 记录文件的每一次改动，make 按一份叫 Makefile 的文件里写好的命令去调用 gcc。终端和 shell 上一章说过了，您已经在用 Linux 的话，打开终端，把下面的命令各敲一遍，每一条后面按回车。

```sh
gcc --version
```

```text
gcc (GCC) 16.2.1 20260810
Copyright (C) 2026 Free Software Foundation, Inc.
This is free software; see the source for copying conditions.  There is NO
warranty; not even for MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
```

```sh
git --version
```

```text
git version 2.56.1
```

```sh
make --version
```

```text
GNU Make 4.4.1
Built for x86_64-pc-linux-gnu
Copyright (C) 1988-2023 Free Software Foundation, Inc.
License GPLv3+: GNU GPL version 3 or later <https://www.gnu.org/licenses/gpl.html>
This is free software: you are free to change and redistribute it.
There is NO WARRANTY, to the extent permitted by law.
```

这几段输出是笔者电脑上的，版本号和您的不一样不要紧。`--version` 是两个短横线加 version，意思是问程序报一下自己的版本。要是有哪一条打出的是 `command not found`，说明电脑上没装它。[WSL 2 环境](../../tutorial/host/00_wsl2.md) 那一课里有一条 `sudo apt install git build-essential python3 python3-pip -y`，build-essential 里带着 gcc 和 make，装好再回来接着走。这条安装命令笔者在这台电脑上没有跑，因为它没有 sudo，装法以那一课为准。您要是用 Windows，这一课从头到尾都在 WSL 2 里做，装好 Linux 以后再回来。

## 第一份程序：从终端写出来、编出来、跑起来

写单片机程序的时候，您多半是在 IDE 里点一下编译，再点一下下载。在 Linux 上这两步都是在终端里敲命令完成的，编辑器也只是一个普通程序。咱们给这一课建一个练习目录，后面的东西都放在里面。`~` 代表您的主目录，也就是登录以后默认所在的那个目录。

```sh
mkdir ~/rk-lesson-02
cd ~/rk-lesson-02
```

`mkdir` 新建目录，`cd` 进去。两条命令都没有输出，Linux 的习惯是成功了就不说话。您要是忘了自己在哪个目录，敲 `pwd`，它会打出当前目录的完整路径。接下来咱们把程序写出来。很多教程用 nano 这个编辑器，笔者这台电脑上没有装它，敲 `nano` 会被 shell 告诉找不到：

```sh
nano hello.c
```

```text
bash: nano: command not found
```

这句开头的 bash 是当时敲命令的那个 shell 的名字，也就是终端里负责读您命令的那个程序。笔者在上一篇用的是 zsh，这一篇的命令在 bash 里跑，所以回话是 bash 的措辞。换一个 shell 措辞会变，`command not found` 这几个词不变。下面咱们用两种办法写同一个文件。第一种不打开任何编辑器，用 cat 配合一段叫 heredoc 的写法，把几行字直接塞进文件：

```sh
cat > hello.c <<'EOF'
#include <stdio.h>

int main(void)
{
    printf("Hello, Linux!\n");
    return 0;
}
EOF
```

咱们一行一行看这条命令。`cat` 平时的活是把一个文件的内容打到屏幕上，`> hello.c` 把它要打的东西改道写进 hello.c 这个文件，`<<'EOF'` 告诉 cat 从接下来这几行读输入，直到看见单独一行 EOF 为止。于是这七行 C 代码就成了文件的内容。`'EOF'` 两边的单引号让 cat 原样接收这些字，不对 `$` 之类的符号做任何替换。敲完最后一行 EOF 回车，命令就结束了，屏幕上什么都不会出现。想确认文件写对了，再用 cat 看一遍：

```sh
cat hello.c
```

```text
#include <stdio.h>

int main(void)
{
    printf("Hello, Linux!\n");
    return 0;
}
```

这份程序和您给单片机写的 main 结构一样，区别是这里的 printf 来自 C 标准库，由 Linux 提供，打出来的字会出现在终端里。`#include <stdio.h>` 把 printf 的声明拿进来，`\n` 是换行。

第二种办法是用 vim。Linux 上一般都装着它，可是它和您用过的编辑器都不像，刚打开时处在一个叫普通模式的状态，这时候敲的每个字母都是命令。`vim hello.c` 打开文件以后，咱们只需要这么几个动作：

- `i` 进入插入模式，从这一刻起敲的字才真的是字。
- 把上面那七行照着敲进去。
- 按 Esc 回到普通模式。
- 输入 `:wq` 再回车，w 是写入，q 是退出。

这四步敲完，文件就和 cat 写出来的一模一样。要是中途敲乱了想放弃，输入 `:q!` 再回车，它不保存直接退出，文件还是打开之前的样子。您要是更习惯 VS Code 这类编辑器，用它改文件也完全可以，改完回到终端编译就行。电脑上没有 vim 的话，上面 heredoc 那个办法也够用。

接下来咱们用 gcc 把 hello.c 翻译成一份机器指令。gcc 默认把结果叫做 a.out，`-o hello` 让它改名为 hello：

```sh
gcc hello.c -o hello
```

它又什么都没说，说明编译成功。咱们用 ls 看一眼目录里多了什么：

```sh
ls
```

```text
hello
hello.c
```

多出来的 hello 就是编出来的程序本身，它是一个文件，里面是机器指令。咱们运行它：

```sh
./hello
```

```text
Hello, Linux!
```

开头的 `./` 不能省。您要是只敲 `hello`，shell 会去一串固定的目录里找程序，当前目录不在那串目录里，于是它回答找不到：

```sh
hello
```

```text
bash: hello: command not found
```

`./` 的意思是当前目录下的，写上它，shell 就知道该去哪里找。以后咱们运行自己编出来的程序，前面都带着 `./`。

## 第一条编译错误

程序能跑以后，咱们故意把它弄坏。用 vim 打开 hello.c，输入 `/;` 再回车，光标会跳到文件里第一个分号上，按 `x` 删掉它，再 `:wq` 保存退出。第 5 行末尾的分号没了，C 语言里每一句的结尾本来都要有它。再编译一次：

```sh
gcc hello.c -o hello
```

```text
hello.c: In function 'main':
hello.c:5:30: error: expected ';' before 'return'
    5 |     printf("Hello, Linux!\n")
      |                              ^
      |                              ;
    6 |     return 0;
      |     ~~~~~~
```

咱们把这几行一个一个看。第一行 `hello.c: In function 'main'` 说的是出事的文件和函数。第二行 `hello.c:5:30:` 是位置，文件名、第 5 行、第 30 列，冒号后面才是正题，`error` 说明这一条是错误，`expected ';' before 'return'` 是编译器的原话，它在读到 return 这个词的时候发现前面少了一个分号。第 5 行一共 29 个字符，第 30 列就是 `)` 右边那个空位，下面那行用 `^` 指的正是这个位置，再下面一行 gcc 直接把缺的东西 `;` 摆在那里给您看。最后两行是第 6 行的原文，`~~~~~~` 画在 return 下面，标的是编译器读到哪个词的时候发现的问题。

C 语言里分号是一句的结尾，编译器读到第 6 行的 return 才确定第 5 行那句话已经结束了，却没有分号，所以报错里会把 return 也画出来。以后您看到 error，就按这个顺序找，文件、行、列，再看冒号后面那句人话。

这一条报错有一个和单片机 IDE 很不一样的地方，值得您停一下。`error` 的意思是编译到此为止，没有生成新的程序。咱们用 ls 看，hello 这个文件还在，可它还是上一次编译成功时留下的旧文件，`./hello` 照样打得出 Hello, Linux!。gcc 失败的时候不会动旧文件，所以判断编译有没有过，看的是屏幕上有没有 error，不能看 `./hello` 能不能跑。

咱们把它修好。在 vim 里按 `5G` 跳到第 5 行，再按 `$` 到行尾，光标停在 `)` 上，按 `a` 在光标后面进入插入模式，补一个 `;`，Esc，`:wq`。再编译，屏幕上又是空的，`./hello` 打出 Hello, Linux!。

error 旁边还有一种叫 warning 的东西，咱们也亲手看一次。这次在第 5 行下面加一句写错的 printf。在 vim 里按 `5G$` 到第 5 行末尾，按 `o` 在下面新开一行并进入插入模式，vim 默认不自动缩进，敲四个空格和上一行对齐，再输入 `printf("%d\n", "Hello");`，Esc，`:wq`。这句想用一个整数占位符 `%d` 去打印一串字，类型对不上。编译：

```sh
gcc hello.c -o hello
```

屏幕上什么都没有，编译成功了。咱们运行它，打出来的是：

```text
Hello, Linux!
1666150418
```

第二行那个大数没有任何意义，它是一串字的地址被当成整数打了出来，您每运行一次它都可能变。笔者跑了两次，另一次打出来的是 1298837522。这种错误笔者这个 gcc 16.2.1 默认不检查，要加 `-Wall` 打开一组常用警告，它才把问题指出来：

```sh
gcc -Wall hello.c -o hello
```

```text
hello.c: In function 'main':
hello.c:6:14: warning: format '%d' expects argument of type 'int', but argument 2 has type 'char *' [-Wformat=]
    6 |     printf("%d\n", "Hello");
      |             ~^     ~~~~~~~
      |              |     |
      |              int   char *
      |             %s
```

位置还是文件、行、列的写法，第 6 行第 14 列落在 `%d` 的 `d` 上。`warning` 和 error 的区别就在这里，它说这件事可疑，但程序照样编出来了，`ls` 看 hello 在，`./hello` 也跑得动。下面几行用 `~^` 和 `~~~~~~~` 把 `%d` 和 `"Hello"` 分别框出来，中间注着 `int` 和 `char *`，告诉您占位符要的是整数，送进去的却是一个指向字符的指针。最底下那行 `%s` 是 gcc 顺手给的建议，把 `%d` 换成 `%s` 类型就对上了。课程后面的 Makefile 里一直带着 `-Wall -Wextra`，就是让编译器替咱们多看几眼。把第 6 行删掉，在 vim 里按 `6G` 再按 `dd`，用 `gcc -Wall -Wextra hello.c -o hello` 重编，这次一个警告都没有。

## 用 Git 取课程示例

接下来咱们要用的程序叫 uptime，放在课程仓库 rk-forge 里，这个仓库用 Git 管着。Git 是一个记录文件每一次改动的工具。您每改完一轮，可以请它拍一张快照存起来，一张快照叫一次提交，英文是 commit，上面记着改了什么、谁改的、什么时候改的。有了这些快照，您随时能查某个文件在两次提交之间改了哪几行，也能把文件恢复到上一次提交的样子。仓库放在 GitHub 这个网站上，把仓库连同它的全部历史复制一份到自己电脑上，叫克隆。

```sh
cd ~
git clone https://github.com/Awesome-Embedded-Learning-Studio/rk-forge.git
```

```text
Cloning into 'rk-forge'...
```

在终端里您还会看到几行 `remote: Enumerating objects` 一类的进度滚过去，笔者是在没有终端的环境里跑的，所以只留下了第一行。克隆完，当前目录下多了一个 rk-forge 目录，咱们进去看看 Git 怎么描述它的状态：

```sh
cd rk-forge
git status
```

```text
On branch main
Your branch is up to date with 'origin/main'.

nothing to commit, working tree clean
```

`git status` 说的是，您在 main 这条分支上（分支是 Git 里一条独立的进度线，克隆下来的仓库默认就在叫 main 的这一条），本地这一份和 `origin/main` 一模一样，`origin` 指的是克隆来源那份仓库。最后一句告诉咱们，自从上一次提交以来没有任何文件改动。示例程序在 `document/textbook/examples/uptime` 下面：

```sh
ls document/textbook/examples/uptime
```

```text
Makefile
README.md
test.sh
uptime.c
```

uptime.c 是源码，Makefile 告诉 make 怎么编译，test.sh 是一组固定输入的测试，README.md 是说明，可以不看。咱们进到这个目录，用 make 编译：

```sh
cd document/textbook/examples/uptime
make
```

```text
cc -Wall -Wextra -std=c11 -O2 -o uptime uptime.c
```

make 把它执行的命令打了出来。`cc` 是编译器的另一个名字，在笔者这台电脑上就是 gcc。`-Wall -Wextra` 打开两组警告，`-std=c11` 按 C 的 2011 版标准编译，`-O2` 开二级优化，`-o uptime` 给产物起名。这一行您手敲也行，make 的用处是替咱们记住它，并且在源码没改的时候不重复干活：

```sh
make
```

```text
make: Nothing to be done for 'all'.
```

它比了 uptime.c 和 uptime 两个文件的时间，源码没变过，就什么都不做。咱们运行一下，给 3661：

```sh
./uptime 3661
```

```text
1 时 1 分 1 秒
```

3661 秒是 3600 加 61，正好一小时零一分零一秒。您再换一个超过一天的数试试：

```sh
./uptime 93784
```

```text
1 天 2 时 3 分 4 秒
```

93784 等于 86400 加 2 乘 3600 加 3 乘 60 加 4，您可以用计算器核一遍。不带参数运行，它就去读 `/proc/uptime`，也就是暂时无板那一课的串口记录里，操作员在板子上用 `awk` 取过第一列的那个文件：

```sh
cat /proc/uptime
```

```text
150708.51 2993468.88
```

```sh
./uptime
```

```text
读到：150708.51 2993468.89
1 天 17 时 51 分 48 秒
```

文件里两列数，第一列是开机到现在的秒数，第二列是所有 CPU 核空闲时间的总和，咱们的程序只读第一列。cat 和 ./uptime 隔了一瞬间，第二列差了 0.01，第一列没来得及变。150708 秒换算回去是 86400 加 64308，64308 又是 17 乘 3600 加 3108，3108 是 51 乘 60 加 48，和程序打出来的 1 天 17 时 51 分 48 秒对得上。那份记录里的 `c2-300.87` 就是这个文件的第一列，只是那次是在板子上读的。

## 改一行输出，请 Git 说说改了什么

现在咱们动手改它。用 vim 打开 uptime.c，输入 `:29` 回车跳到第 29 行，把光标挪到 `printf(` 后面那个引号上，按 `a` 进入插入模式，输入 `开机` 和一个空格，按 Esc，`:wq`。这一行变成：

```c
        printf("开机 %ld 时 %ld 分 %ld 秒\n", hours, minutes, secs);
```

咱们暂不编译，问 Git 看出了什么：

```sh
git status
```

```text
On branch main
Your branch is up to date with 'origin/main'.

Changes not staged for commit:
  (use "git add <file>..." to update what will be committed)
  (use "git restore <file>..." to discard changes in working directory)
	modified:   uptime.c

no changes added to commit (use "git add" and/or "git commit -a")
```

上次这里是 working tree clean，现在多出一段 Changes not staged for commit，底下列着 `modified: uptime.c`，Git 发现这个文件和上一次提交不一样了。括号里两行是它给您的下一步提示，这会儿用不上。要看具体改了哪几个字，用 git diff：

```sh
git diff
```

```text
diff --git a/document/textbook/examples/uptime/uptime.c b/document/textbook/examples/uptime/uptime.c
index df73098..99b04f4 100644
--- a/document/textbook/examples/uptime/uptime.c
+++ b/document/textbook/examples/uptime/uptime.c
@@ -26,7 +26,7 @@ static void print_duration(double seconds)
     if (days > 0)
         printf("%ld 天 %ld 时 %ld 分 %ld 秒\n", days, hours, minutes, secs);
     else
-        printf("%ld 时 %ld 分 %ld 秒\n", hours, minutes, secs);
+        printf("开机 %ld 时 %ld 分 %ld 秒\n", hours, minutes, secs);
 }

/*
```

咱们从上往下读。开头四行说的是哪个文件，`diff --git` 后面 `a/` 开头是改动前那份，`b/` 开头是改动后那份，`index` 后面是这两份在 Git 内部的编号。`@@ -26,7 +26,7 @@` 这一行叫块头，它说下面这一段改动在旧文件里从第 26 行起共 7 行，在新文件里也是从第 26 行起共 7 行，块头后面顺手写上这段代码所在的函数 `print_duration`，方便您定位。再往下，每行开头有一个符号，空格表示这行没动，只是让您看清上下文，`-` 表示这行被删掉了，`+` 表示这行是新加的。咱们只改了一行，所以一减一加，中间那几个字 `开机 ` 就是全部差别。

现在咱们编译运行，看新文字：

```sh
make
```

```text
cc -Wall -Wextra -std=c11 -O2 -o uptime uptime.c
```

```sh
./uptime 3661
```

```text
开机 1 时 1 分 1 秒
```

这次 make 没有偷懒，因为 uptime.c 比 uptime 新了。咱们不要这个改动，让 Git 把文件恢复成上一次提交的样子：

```sh
git checkout -- uptime.c
```

```sh
git status
```

```text
On branch main
Your branch is up to date with 'origin/main'.

nothing to commit, working tree clean
```

`git checkout -- 文件名` 的意思是用上一次提交里那份覆盖现在的文件。咱们刚才加的 `开机` 两个字没有了，`git diff` 什么都不会打。再 `make` 它会重新编译一次，因为文件的时间变了，`./uptime 3661` 打回来的又是 `1 时 1 分 1 秒`。这一条命令没有回收站，被覆盖掉的改动找不回来，您用它以前想清楚。

## 把一个文件存进历史：add、commit 和您的名字

刚才那次改动被咱们扔掉了。要是要留下呢？咱们用第一份程序 hello.c 练一遍存进历史的动作。把 hello.c 复制到仓库根目录下：

```sh
cd ~/rk-forge
cp ~/rk-lesson-02/hello.c .
git status
```

```text
On branch main
Your branch is up to date with 'origin/main'.

Untracked files:
  (use "git add <file>..." to include in what will be committed)
	hello.c

nothing added to commit but untracked files present (use "git add" to track)
```

`cp` 最后那个 `.` 是当前目录。Git 把 hello.c 列在 Untracked files 下面，untracked 的意思是这个文件摆在仓库里，咱们却从来没告诉过 Git 要管它。要让 Git 管它，咱们用 git add：

```sh
git add hello.c
git status
```

```text
On branch main
Your branch is up to date with 'origin/main'.

Changes to be committed:
  (use "git restore --staged <file>..." to unstage)
	new file:   hello.c
```

hello.c 从 untracked 挪到了 Changes to be committed 下面，变成一个 new file，这一步叫暂存，暂存区就是准备拍进下一张快照的清单。咱们这里故意只加这一个文件，编译出来的程序那种东西不该进历史。现在拍快照，`-m` 后面是这次提交的说明：

```sh
git commit -m "加入 hello.c"
```

在一台新装的 Linux 上，这一步会停下来，Git 说它不知道您是谁：

```text
Author identity unknown

*** Please tell me who you are.

Run

  git config --global user.email "you@example.com"
  git config --global user.name "Your Name"

to set your account's default identity.
Omit --global to set the identity only in this repository.

fatal: empty ident name (for <charliechen@GUANHAOCHE-NB9R.localdomain>) not allowed
```

每一张快照都要记下作者是谁，Git 没有名字就拒绝提交。它建议的两条命令带着 `--global`，那是写进您这个用户的全局配置，以后这台电脑上所有仓库都用这个名字。咱们这节课不加 `--global`，名字只写进这份克隆目录自己的配置，别处的仓库不受影响。名字和邮箱随便填一个就行，它们只是写进快照的标记，没有人核对，也不会发给谁。最后一行里 `GUANHAOCHE-NB9R` 是笔者电脑的主机名，您看到的是自己的。

```sh
git config user.name "rk-student"
git config user.email "rk-student@example.com"
git config user.name
```

```text
rk-student
```

第三条是咱们把刚写进去的名字读回来核对。再提交一次：

```sh
git commit -m "加入 hello.c"
```

```text
[main ebdd87a] 加入 hello.c
 1 file changed, 7 insertions(+)
 create mode 100644 hello.c
```

这次成了。`ebdd87a` 是这张快照的编号，方括号里说它在 main 分支上，底下说一个文件变了、加了七行。咱们看一眼历史：

```sh
git log --oneline -3
```

```text
ebdd87a 加入 hello.c
3d6593e 加入课程示例 uptime
26776eb feature: 初步定下基本的大框todo，后续整理一下路线准备公布一下 (#44)
```

最新的排在最上，每行是编号加说明。咱们可以看到中间那行是把 uptime 示例放进仓库的那次提交，最底下是更早的一次。再 `git status`，它会说本地比 `origin/main` 多了一张快照，并且提示可以 `git push` 推上去：

```text
On branch main
Your branch is ahead of 'origin/main' by 1 commit.
  (use "git push" to publish your local commits)

nothing to commit, working tree clean
```

咱们不推，这张快照只在您电脑上，GitHub 上的仓库一点没变。

## 读 uptime.c：字符串、指针和函数参数

程序会跑了，咱们回头读它。uptime.c 一共 103 行，main 在后半部分。您写单片机程序时 main 多半是 `int main(void)`，这份程序多了一对参数：

```c
int main(int argc, char *argv[])
```

`argc` 是 argument count，命令行上带着几个词。`argv` 是 argument vector，那些词本身。咱们用一个小程序把它们打出来看：

```sh
cd ~/rk-lesson-02
cat > argv.c <<'EOF'
#include <stdio.h>

int main(int argc, char *argv[])
{
    printf("argc = %d\n", argc);
    for (int i = 0; i < argc; i++)
        printf("argv[%d] = %s\n", i, argv[i]);
    return 0;
}
EOF
gcc -Wall -Wextra argv.c -o argv
./argv 3661
```

```text
argc = 2
argv[0] = ./argv
argv[1] = 3661
```

您敲了两个词，`./argv` 和 `3661`，程序名自己也算一个，所以 argc 是 2。`argv[0]` 是程序被启动时的名字，真正的参数从 `argv[1]` 开始。不带参数运行 `./argv`，argc 是 1，argv[1] 是一个空指针，拿它当字符串去读就出错了，所以 uptime.c 第 69 行要用 `if (argc > 1)` 确认有参数再读。`./argv abc 12x` 则是 argc 等于 3，三个词都在：

```sh
./argv
./argv abc 12x
```

```text
argc = 1
argv[0] = ./argv
```

```text
argc = 3
argv[0] = ./argv
argv[1] = abc
argv[2] = 12x
```

`char *argv[]` 这个写法您在单片机的代码里可能没见过，它是一个数组，每个元素都是 `char *`，也就是指向一个字符的指针。咱们说的字符串，在 C 里就是内存里连续的一串字符，末尾一个数值为 0 的字符 `\0` 表示到底了，`char *` 指向这串字符的第一个。uptime.c 第 70 行把 `argv[1]` 交给 parse_seconds，传的是这串字的地址，字本身还在原处。

### 从一串字里取出数字：strtod 和那个 end

咱们看 `parse_seconds` 从输入取数的这几行：

```c
    char *end;
    double value;

    errno = 0;
    value = strtod(text, &end);
    if (end == text || errno == ERANGE || !(value < (double)LONG_MAX + 1.0)) {
```

您可以分别看 `||` 两侧的条件，只要有一项成立就报错。`end == text` 表示没读到数字。`ERANGE` 表示转换超出了能表示的范围。程序还要把秒数转成 `long`，所以它要求结果小于这个整数类型的上限加一。这样无穷大和 `nan`（不是数值的特殊浮点值）也过不了检查。

`strtod` 是 string to double，C 标准库里把一串字开头的数字读成 double 的函数。它从 text 的第一个字符开始读，跳过开头的空格，读到数字结束为止，然后需要告诉调用者两件事，读出来的数是多少，读到了哪里。数可以用返回值给，读到了哪里得另想办法，因为一个函数只有一个返回值。办法是咱们传一个指针变量 `end` 的地址 `&end` 进去，strtod 把停下来的位置写进 `end` 里。函数返回以后，`end` 指向那串字里第一个没被读掉的字符。

口说无凭，咱们把 end 指向的字符打出来：

```sh
cat > strtod_demo.c <<'EOF'
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char *argv[])
{
    char *end;
    double value;

    if (argc < 2)
        return 1;
    value = strtod(argv[1], &end);
    printf("value = %f\n", value);
    printf("end 停在：%s\n", end);
    printf("走过了 %ld 个字符\n", (long)(end - argv[1]));
    return 0;
}
EOF
gcc -Wall -Wextra strtod_demo.c -o strtod_demo
./strtod_demo "3661.50 100.25"
./strtod_demo abc
./strtod_demo 12x
```

```text
value = 3661.500000
end 停在： 100.25
走过了 7 个字符
```

```text
value = 0.000000
end 停在：abc
走过了 0 个字符
```

```text
value = 12.000000
end 停在：x
走过了 2 个字符
```

输入 `3661.50 100.25` 时 strtod 读掉了 `3661.50` 这七个字符，咱们从输出里能对上，`end` 就停在后面的空格上，所以用 `%s` 打 end 会打出从那个空格开始的剩下部分。`end - argv[1]` 是两个地址相减，得到的是相隔几个字符，正好 7。输入 `abc` 时开头没有数字，strtod 一个字符也没读，end 还停在开头，和 text 相等，这就是 uptime.c 第 43 行 `if (end == text)` 判断的事，它打出的 `第一列不是数字` 就是从这里来的。输入 `12x` 时读掉了 `12`，停在 `x` 上，`x` 既不是空白也不是行尾，第 48 行那条 `*end` 的检查会把它拦下来，报的是 `第一列后面有意外的字符`。`*end` 里的 `*` 是取 end 指向的那个字符。

### char line[128] 和 fgets 留下的换行

咱们再往上看 main 里开头的几个变量：

```c
    const char *path;
    char line[128];
    char *newline;
    double seconds;
    FILE *fp;
```

`char line[128]` 是 128 个字符的数组，给从文件里读出来的一行字当容器。数组本身就是那 128 个字符占着的那块内存，`char *` 只是存一个地址，两者在 C 里是两回事。`FILE *fp` 也是一个指针，指向 C 标准库替咱们管理文件的一个结构体，咱们不碰它内部，只把它的地址在 fopen、fgets、fclose 之间传来传去。

咱们把第 80 行到第 91 行那几步单独写成一个小程序，看 fgets 到底读进了什么：

```sh
printf '3661.00 100.00\n' > up.txt
cat > fgets_demo.c <<'EOF'
#include <stdio.h>
#include <string.h>

int main(void)
{
    char line[128];
    char *newline;
    FILE *fp;

    printf("sizeof(line) = %zu\n", sizeof(line));
    fp = fopen("up.txt", "r");
    if (fp == NULL) {
        printf("打不开 up.txt\n");
        return 1;
    }
    if (fgets(line, sizeof(line), fp) == NULL) {
        printf("up.txt 里没有内容\n");
        fclose(fp);
        return 1;
    }
    printf("fgets 读到的内容：[%s]\n", line);
    fclose(fp);

    newline = strchr(line, '\n');
    if (newline != NULL)
        *newline = '\0';
    printf("去掉换行以后：[%s]\n", line);
    return 0;
}
EOF
gcc -Wall -Wextra fgets_demo.c -o fgets_demo
./fgets_demo
```

```text
sizeof(line) = 128
fgets 读到的内容：[3661.00 100.00
]
去掉换行以后：[3661.00 100.00]
```

第一行印证了咱们刚说的，line 是 128 个字符。第二行很有意思，`]` 跑到了下一行，因为 fgets 读到换行符为止，并且把那个换行符也放进数组里。uptime.c 第 94 行用 `strchr(line, '\n')` 在数组里找换行符，找到的话第 96 行用 `*newline = '\0'` 把它改成字符串的结束符，于是打出来的是 `读到：3661.00 100.00`，后面干干净净。`fopen` 的 `"r"` 表示只读打开，返回 NULL 就是没打开，第 81 行据此报 `打不开`。`fclose` 是用完把文件交还给系统。

### getenv：从环境变量拿文件名

main 里还有一句咱们在单片机程序里不会用到的：

```c
    path = getenv("UPTIME_FILE");
    if (path == NULL)
        path = UPTIME_PATH;
```

环境变量是 shell 维护的一张表，每个程序启动时都会拿到一份，程序可以用 getenv 按名字查。咱们写个小程序把它打出来：

```sh
cat > env_demo.c <<'EOF'
#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    char *path = getenv("UPTIME_FILE");

    if (path == NULL)
        printf("UPTIME_FILE 没有设置\n");
    else
        printf("UPTIME_FILE = %s\n", path);
    return 0;
}
EOF
gcc -Wall -Wextra env_demo.c -o env_demo
./env_demo
UPTIME_FILE=up.txt ./env_demo
```

```text
UPTIME_FILE 没有设置
```

```text
UPTIME_FILE = up.txt
```

`UPTIME_FILE=up.txt` 写在命令前面，是给这一条命令单独设一个环境变量，命令结束它就没了。没设的时候 getenv 返回 NULL，uptime.c 就退回去读 `/proc/uptime`。这个开关是给测试用的，test.sh 靠它让程序去读几个内容已知的小文件。咱们也试一次，回到 uptime 目录：

```sh
cd ~/rk-forge/document/textbook/examples/uptime
printf '3661.00 100.00\n' > up.txt
UPTIME_FILE=up.txt ./uptime
UPTIME_FILE=/none ./uptime
echo $?
rm up.txt
```

```text
读到：3661.00 100.00
1 时 1 分 1 秒
```

```text
打不开 /none：No such file or directory
```

```text
1
```

第一条命令程序没有碰 `/proc/uptime`，读的是咱们写的 up.txt，`读到：` 那行就是文件原文。第二条给了一个不存在的路径，fopen 返回 NULL，程序把原因打出来，`No such file or directory` 这句英文来自操作系统，strerror 把错误码翻译成人话。第三条 `echo $?` 打出的是上一条命令的退出码，程序在出错分支里 `return 1`，所以是 1，成功时它是 0。test.sh 里每一个用例都比较退出码、正常输出和错误输出，这几样都要对上才算 ok。用完把 up.txt 删掉，免得它留在仓库目录里被 Git 当成 untracked 文件。

## 跑一遍测试

uptime.c 的内容咱们看过了，最后把它的测试跑一遍。`make clean` 删掉编译产物，`make test` 会编译，再运行 test.sh：

```sh
make clean
make test
```

```text
rm -f uptime uptime-*
```

```text
cc -Wall -Wextra -std=c11 -O2 -o uptime uptime.c
./test.sh
ok    固定输入 3661
ok    固定输入 0
ok    固定输入 86399
ok    固定输入 93784 跨天
ok    固定输入 3661.9 截断
ok    参数不是数字
ok    参数带多余字符
ok    参数是负数
ok    文件打不开
ok    文件为空
ok    文件首列不是数字
ok    文件首列带多余字符
ok    文件里的 3661.00

本机 /proc/uptime 的实际读数（不计入通过与否）：
读到：150709.39 2993485.22
1 天 17 时 51 分 49 秒
```

13 个 ok，没有 FAIL。咱们认得的几个都在里面，3661 换算成 1 时 1 分 1 秒，`3661.9` 被截断成 3661，`abc` 和 `12x` 分别被第 43 行和第 48 行拦下。`make clean` 那一行 `rm -f uptime uptime-*` 就是 Makefile 里 clean 的命令。您要是想看 FAIL 长什么样，把 uptime.c 第 29 行的 `时` 改成别的字再跑一次 `make test`，记得改完用 `git checkout -- uptime.c` 恢复。

最后咱们亲手核对这一课要求的输出：

```sh
./uptime 3661
```

```text
1 时 1 分 1 秒
```

```sh
./uptime abc
echo $?
```

```text
第一列不是数字：abc
```

```text
1
```

`./uptime abc` 那句提示走的是错误输出。咱们把它改道进文件，屏幕上就什么都没有，可文件里躺着那句话：

```sh
./uptime abc 2> err.txt
cat err.txt
rm err.txt
```

```text
第一列不是数字：abc
```

`2>` 是把程序的错误输出改道写进文件。咱们平时说的输出在 shell 这里分成两路，用数字编号，1 是正常输出，2 是错误输出，`>` 前面写 2 就是改道错误那一路。`读到：` 和 `1 时 1 分 1 秒` 那些字走的是正常输出，和错误输出各走各的路，test.sh 才能把它们分开比较。做完咱们把 err.txt 删掉。

## 动手检查

- [ ] 我在电脑上跑通了 `gcc --version`、`git --version` 和 `make --version`，版本号都看到了。
- [ ] 我用 cat 的 heredoc 或者 vim 写出了 hello.c，用 `gcc hello.c -o hello` 编译，用 `./hello` 看到了 Hello, Linux!。
- [ ] 我删掉过一个分号，在 gcc 的报错里认出了文件名、行号和列号，再把它补回去。
- [ ] 我克隆了课程仓库，在 `document/textbook/examples/uptime` 下用 make 编出 uptime，给它 3661 得到 1 时 1 分 1 秒。
- [ ] 我改过第 29 行的输出文字，用 `git diff` 看到了 `-` 行和 `+` 行，再用 `git checkout -- uptime.c` 恢复。
- [ ] 我用 `git add` 和 `git commit` 把一个新文件存进了历史，在 `git log` 里找到了它。
- [ ] 我不带参数运行过 `./uptime`，用 `/proc/uptime` 第一列的数自己算了一遍，和程序的输出对得上。
- [ ] 我跑过 `make test`，看到了 13 个 ok，也给过 `./uptime abc`，用 `echo $?` 读到退出码 1。
- [ ] 我知道这份程序还没有在开发板上跑过，板上的验证留给后面的课。

**作者复做记录**（2026-12-16）：笔者在 WSL 2 里的 Arch Linux 上复做，内核 6.18.33.2-microsoft-standard-WSL2，gcc 16.2.1，git 2.56.1，GNU Make 4.4.1，vim 9.2，命令在 bash 5.3.20 里执行，正文里每条命令和输出都是这台电脑上跑出来的原文。笔者的沙箱把主目录挂成只读，每条命令又各自分到一个用完即删的 /tmp，所以练习目录实际放在 /tmp/rk-lesson-02，每跑一组命令重新建一次，正文按读者习惯写成 ~/rk-lesson-02，输出里没有出现过路径，只有两条 command not found 是用交互模式的 bash 跑出来的。Git 那一节有几处和读者的做法不一样，笔者照实写在这里。从 GitHub 克隆那条命令笔者跑了，克隆成功，但远端和本地提交里都还没有 document/textbook 这个目录，`ls rk-forge/document/textbook` 报的是 No such file or directory，所以后面的输出都来自本地克隆 `git clone /home/charliechen/rk-forge /tmp/rk-lesson-02/rk-forge`。为了模拟发布后的状态，笔者把工作区里的 document/textbook/examples 整个目录和工作区里改过的 .gitignore 拷进克隆目录，在里面 `make clean` 删掉拷进来的两个旧产物，`git add` 以后用 `git commit -m "加入课程示例 uptime"` 提交了一次，再用 `git update-ref refs/remotes/origin/main HEAD` 把克隆里的 origin/main 指到这次提交上，正文里 `git status` 的 up to date 和 `git log` 里中间那行 `3d6593e` 都是这次模拟的结果，编号每次复做都会变。这台电脑的全局配置里已经有作者身份，正文里那段 Please tell me who you are 是用 `GIT_CONFIG_GLOBAL=/dev/null GIT_CONFIG_SYSTEM=/dev/null` 把全局和系统配置遮住以后跑出来的，最后一行的主机名是笔者电脑的。vim 的按键没有手敲，笔者把 `i`、`/;`、`x`、`5G$a;`、`o`、`dd`、`:wq`、`:q!` 这些键序列写进文件，用 `vim -u NONE -i NONE -s` 喂给 vim，再 `cat` 核对文件内容，和正文描述一致。笔者没有在新装的 WSL 2 上验证身份缺失的报错和 `sudo apt install` 那条安装命令，这台电脑没有 sudo。笔者也没有在开发板上跑过程序，没有交叉编译，那是后面的事。`make test` 最后几行读本机 /proc/uptime 的数字随开机时长变化，不计入通过与否。工作区里 examples/uptime 目录下本来就有的 uptime 和 uptime-aarch64 两个产物笔者没有动，它们的修改时间还是 12:44 和 12:45，笔者自己的编译都在克隆目录里做，用 `make clean` 清掉了，/tmp 下的练习目录随沙箱一起消失。

## 下一步

下一课咱们用同一份源码[编出 ARM 版本](03-cross-compile-and-qemu.md)，在电脑上用 QEMU 运行它。输入还是 3661 秒，您可以直接拿这一课的结果来比。
