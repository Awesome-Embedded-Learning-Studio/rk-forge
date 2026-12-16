---
title: 把电脑上的程序编成 ARM 的
---

# 把电脑上的程序编成 ARM 的

> 这一课也不需要开发板。咱们在电脑上把上一课的 uptime 编出一份 ARM 版本，看着它在电脑上跑不起来，再借一个叫 qemu 的模拟器把它跑起来，把路径不对、没有执行权限、缺少运行库这三种错各犯一遍。等板子到了手，您在板上碰到的报错，和这一课见过的是同一批。
>
> 用到的还是 [examples/uptime/](../examples/uptime/README.md) 里的 `uptime.c` 和 `Makefile` 两个文件。练习不要在仓库里做，咱们拷到一个临时目录里，比如 `mkdir /tmp/up-demo && cd /tmp/up-demo`，把 `uptime.c` 和 `Makefile` 拷进去，用完删掉。

[篇目录](index.md) · [入门教材](../index.md)

## 反过来试一次：ARM 的程序在电脑上跑不动

上一课咱们在本机编译过 uptime，跑得好好的。现在咱们把方向反过来，用另一套编译器编一份 ARM 版本，然后像运行普通程序一样运行它：

```sh
make CROSS=aarch64 CC=aarch64-linux-gnu-gcc
./uptime-aarch64
```

我这台电脑上的真实输出是这样的：

```text
aarch64-linux-gnu-gcc -Wall -Wextra -std=c11 -O2 -o uptime-aarch64 uptime.c
bash: ./uptime-aarch64: cannot execute binary file: Exec format error
```

编译一步安安静静地过了，一运行就冒出 `Exec format error`，格式不对。原因在处理器上。咱们开发用的电脑，芯片是 x86-64 家族的，它认得一套指令。板子上的芯片是 ARM 家族的，认的是另一套。机器码就是直接喂给芯片的指令，给 x86-64 编出来的，ARM 芯片读不懂，反过来也一样，刚才这个报错就是反方向的证明。

那怎么得到 ARM 能读的程序？用交叉编译。编译器自己仍然是一个跑在咱们电脑上的普通程序，但它生成的机器码是给另一种处理器用的。"交叉"指的就是这个：生成代码的机器和运行代码的机器不是同一种芯片。

如果您用过单片机开发工具，点击编译时它也可能在调用交叉编译器。咱们按名字认一认：`aarch64-linux-gnu-gcc`，三段各有含义。`aarch64` 说生成的机器码给 64 位 ARM 用，`linux` 说目标系统跑的是 Linux 内核，`gnu` 说链接时配的 C 运行库是 GNU 的 glibc。换一种板子，这三段里的某几段就要换。

## 用工具看清两个产物差在哪

光知道名字还不够，咱们让工具直接把两个产物的差别报出来。`file` 命令认文件格式，对两个产物各看一眼：

```sh
file uptime uptime-aarch64
```

```text
uptime:         ELF 64-bit LSB pie executable, x86-64, version 1 (SYSV), dynamically linked, interpreter /lib64/ld-linux-x86-64.so.2, BuildID[sha1]=eee4c105583755e6cb5134c7eddea0382322c140, for GNU/Linux 4.4.0, not stripped
uptime-aarch64: ELF 64-bit LSB pie executable, ARM aarch64, version 1 (SYSV), dynamically linked, interpreter /lib/ld-linux-aarch64.so.1, BuildID[sha1]=e947455d8b1cfeaf3806c73f30e2c8a47f20d98f, for GNU/Linux 3.7.0, not stripped
```

一行一个产物。我编的 `uptime` 写着 x86-64，交叉编出来的 `uptime-aarch64` 写着 ARM aarch64。ELF 是 Linux 可执行文件的标准格式，两种芯片用的是同一种容器，装的东西不同。两行里还各有一个 `dynamically linked`，动态链接，意思是程序自己不带 C 运行库，运行的时候才去找它装进内存，这个细节过几步就要用到。

想看得更细，咱们用 `readelf` 翻这个文件的内部。它输出很长，我各取最要紧的几处。头部记录了给哪种处理器用：

```sh
readelf -h uptime-aarch64
```

```text
  Class:                             ELF64
  Machine:                           AArch64
```

动态段记录了它依赖哪些运行库，咱们接着看：

```sh
readelf -d uptime-aarch64
```

```text
 0x0000000000000001 (NEEDED)             Shared library: [libc.so.6]
```

只依赖一个 `libc.so.6`，就是 glibc 本体。程序头表里还记着一件前面没提的事，咱们翻到下一段看：

```sh
readelf -l uptime-aarch64
```

```text
  INTERP         0x0000000000000294 0x0000000000000294 0x0000000000000294
                 0x000000000000001b 0x000000000000001b  R      0x1
      [Requesting program interpreter: /lib/ld-linux-aarch64.so.1]
```

动态链接的程序在能跑之前，系统得替它把运行库装进内存，干这件事的也是一个文件，叫动态链接器，`/lib/ld-linux-aarch64.so.1`。这一行是程序在说：启动我以前，您得把这个文件给我找到。记住这个路径，等下 qemu 的报错就跟它有关。

## 本机该装哪个编译器，咱们查什么

给哪块板子编程，就装对应的交叉编译器。手头的 RK3506B 板，芯片是 32 位 ARM，对应的工具链名字长这样：`arm-none-linux-gnueabihf-`，结尾的 `hf` 表示用硬件浮点。我用的电脑是 64 位 ARM 工具链已经装好的，您在自己电脑上可以用版本命令确认：

```sh
aarch64-linux-gnu-gcc --version
qemu-aarch64-static --version
```

我这台机器上，前者是 GCC 16.2.0，后者是 qemu-aarch64 11.1.4。工具链自带一份 ARM 的运行库，装在 `/usr/aarch64-linux-gnu/lib/` 下，刚才那个动态链接器就在里面：

```text
ld-linux-aarch64.so.1
libc.so.6
```

如果您只做 ARM64，可以跳过下面这组对照。笔者查 `arm-linux-gnueabihf-gcc` 时没有找到它，后来发现 `/opt` 下另有一套 Arm GNU 14.3.1。它的名字多了 `none`，目录也没加到命令搜索路径里。在放着 `uptime.c` 的练习目录里，咱们用完整路径调用它：

```sh
/opt/arm-gnu-toolchain/bin/arm-none-linux-gnueabihf-gcc -static -o uptime-arm uptime.c
qemu-arm-static ./uptime-arm 3661
```

这里 `-static` 把所需的库代码编进程序，后面咱们会对比文件大小。32 位的模拟器叫 `qemu-arm-static`。笔者这次得到：

```text
1 时 1 分 1 秒
```

## 在 qemu 用户态里把三种错各犯一遍

板子还没到，运行出错的样子咱们照样能见全，靠的是 qemu 的用户态模拟。qemu 是一个模拟器，用户态模式只做一件事：把 ARM 的机器码一条条翻译给电脑的处理器执行，程序要系统提供服务的请求，比如读文件，原样转给咱们电脑的 Linux 内核。它没有模拟一台完整的板子，那是另一个模式，第四篇再讲。

练习继续在临时目录里做。咱们按板子上最常见的顺序，把路径不对、没有执行权限、缺少运行库这三种错各犯一遍，每一种都对着报错认人。

### 错一：缺少运行库

咱们直接把 ARM 产物交给 qemu，看它说什么：

```sh
qemu-aarch64-static ./uptime-aarch64
```

```text
qemu-aarch64-static: Could not open '/lib/ld-linux-aarch64.so.1': No such file or directory
```

就是上一节那个动态链接器。咱们的电脑是 x86-64 的，`/lib/` 底下放的是 x86-64 版的运行库，ARM 版的 `ld-linux-aarch64.so.1` 根本不在那个位置，qemu 找不到，报了出来。解决的办法是给 qemu 指路，`-L` 参数告诉它去哪个目录底下找 ARM 的运行库：

```sh
qemu-aarch64-static -L /usr/aarch64-linux-gnu ./uptime-aarch64
```

```text
读到：154330.03 3062673.99
1 天 18 时 52 分 10 秒
```

跑通了。`-L` 后面那个目录就是工具链自带 ARM 运行库的地方，咱们指定了它，qemu 就到这个目录底下找 `/lib/ld-linux-aarch64.so.1`。

这一步还有个细节值得您停一下：程序没带参数，它去读了 `/proc/uptime`，读到的数是 154330.03。`/proc/uptime` 是内核报开机时长的文件，可这里的内核是咱们电脑的内核，qemu 用户态模式只换指令，不换内核。数字每跑一次都在涨，因为电脑一直开着。要是您想绕开读文件这步，给它一个数字参数就行，换算逻辑和平台无关：

```sh
qemu-aarch64-static -L /usr/aarch64-linux-gnu ./uptime-aarch64 3661
```

```text
1 时 1 分 1 秒
```

### 错二：路径不对

咱们换一个目录，再敲一次程序名：

```sh
cd /tmp
./uptime-aarch64
```

```text
bash: ./uptime-aarch64: No such file or directory
```

这个报错和错一那句长得几乎一样，都写着 No such file or directory，说的却不是同一件事。认人的办法看行首：这句是 `bash:` 领头的，是咱们敲命令的那个 shell 在说它按这个路径找不到文件，`/tmp` 底下根本没有这个文件。错一那句是 `qemu-aarch64-static:` 领头的，文件找到了，是文件里指定的动态链接器没找到。板子上您见到同类报错，看行首是谁在说话，再决定是传错了文件还是少拷了库。

### 错三：没有执行权限

回到临时目录，咱们把文件的执行权限去掉再运行：

```sh
chmod -x uptime-aarch64
./uptime-aarch64
```

```text
bash: ./uptime-aarch64: Permission denied
```

Linux 规定文件带着可执行权限才准当程序运行，咱们用 `chmod -x` 把权限摘了，shell 到门口就停了，根本没轮到 qemu 出场。`Permission denied` 就是权限这关没过。练完恢复回去：

```sh
chmod +x uptime-aarch64
```

三种错到此咱们各见过一次。到了板上，报错的字可能来自板上的 shell 和板上的动态链接器，认行首、分步骤检查的路子是一样的。

## 静态链接：把运行库装进程序里

缺运行库这个错还有一条完全不同的绕法。刚才的程序是动态链接的，咱们换个编法，加 `-static`：

```sh
aarch64-linux-gnu-gcc -static -o uptime-aarch64-static uptime.c
file uptime-aarch64-static
```

```text
uptime-aarch64-static: ELF 64-bit LSB executable, ARM aarch64, version 1 (GNU/Linux), statically linked, BuildID[sha1]=e5127b45de923c20be7d2dd85953ae0d461a682d, for GNU/Linux 3.7.0, with debug_info, not stripped
```

这回 `file` 写的是 statically linked，静态链接。编译器把要用的运行库代码直接装进了程序文件，运行时不再需要动态链接器。验证的办法咱们用最直接的，不带 `-L` 交给 qemu：

```sh
qemu-aarch64-static ./uptime-aarch64-static
```

```text
读到：154333.62 3062744.42
1 天 18 时 52 分 13 秒
```

真跑通了。代价也看得见，咱们用 `ls -l` 把两个文件的个头摆在一起：

```text
-rwxr-xr-x 1 charliechen charliechen  71232 Dec 16 15:00 uptime-aarch64
-rwxr-xr-x 1 charliechen charliechen 881448 Dec 16 15:01 uptime-aarch64-static
```

七万字节对八十八万，差了十来倍，因为库的代码被复制了一份进每个程序，咱们掂量的是板子那点存储装不装得下。手上若有现成的运行库，动态链接加对 `-L` 的路子更省。

## 改一行输出，再编再看

动手检查要求改掉程序的一行输出，重新编译后看见新文字。咱们改打头那行 `printf`，把 `读到：` 换成 `读到(ARM)：`，重新编一遍再跑：

```sh
aarch64-linux-gnu-gcc -Wall -Wextra -std=c11 -O2 -o uptime-aarch64 uptime.c
qemu-aarch64-static -L /usr/aarch64-linux-gnu ./uptime-aarch64
```

```text
读到(ARM)：154340.77 3062883.44
1 天 18 时 52 分 20 秒
```

新文字出来了。从改源码到看见新行为，整条路在电脑上就走得通，这在板子到手以前，是咱们能做的最接近实物的检查。至于拿系统读数核对开机时长，qemu 用户态读的是电脑的 `/proc/uptime`，所以您拿 `cat /proc/uptime` 的第一列和程序打出的 `读到：` 那行对一下，能对上，就等价完成了核对。真正的板上核对，等有板再做。

## 动手检查

- [ ] 我能让 ARM 产物在本机报出 `Exec format error`，并说出这是处理器指令集对不上。
- [ ] 我能用 `file` 和 `readelf -h` 说清两个产物分别给哪种处理器用。
- [ ] 我能用 `readelf -d` 和 `readelf -l` 找出程序依赖的运行库和它要的动态链接器路径。
- [ ] 我在 qemu 里见过缺少运行库的报错，能用 `-L` 指对运行库目录让它跑通。
- [ ] 我能凭报错的行首分清路径不对和缺少运行库这两件事。
- [ ] 我用 `chmod` 摘掉又恢复了执行权限，见过 `Permission denied`。
- [ ] 我对比过动态链接和静态链接两个产物的文件大小，说出静态链接省了什么、贵了什么。
- [ ] 我改过一行输出并重新交叉编译，在 qemu 里看到了新文字。
- [ ] 我知道 qemu 用户态下程序读到的是电脑的 `/proc/uptime`，数字应和电脑的开机时长对得上。

**作者复做记录**（2026-12-16）：笔者在 Arch Linux on WSL 2（bash 5.3.20）上重做了本课全部练习，本机编译器 cc 为 GCC 16.2.1，交叉编译器 aarch64-linux-gnu-gcc 为 GCC 16.2.0，qemu-aarch64-static 为 11.1.4。练习在临时目录 /tmp/up-demo 内完成，源文件从 examples/uptime/ 拷贝，文中所有命令输出为笔者实际运行的原文。正文里的开机秒数（154330.03 等）随机器开机时长变化，读者跑出的数不同是正常的。32 位 ARM 对照使用 `/opt/arm-gnu-toolchain` 下的 GCC 14.3.1 和 `qemu-arm-static`，只验证了静态程序的固定输入。板上的运行与核对未做，留给有板的课。临时目录用完已删除。

## 下一步

这一课无板的部分咱们就走到这里。传文件到板上、选一种传输办法、在板上运行的课还没有写成，要等板子到手以后补进 [篇目录](./)。
