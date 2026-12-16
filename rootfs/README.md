# 根文件系统

Linux 启动后，从根文件系统找到要运行的程序和配置文件。这里按板名存放构建这些文件所需的源码和配置。想修改目标系统的内容，请改这里的输入文件，重新构建后再检查 `out/<板名>/rootfs/`。直接改输出目录里的文件，下次构建时可能会丢失。

| 开发板 | 构建输入 |
| --- | --- |
| RK3506B | [Buildroot 配置与启动脚本](aes/buildroot-external/)、[OpenWrt 配置](aes/openwrt/)、[首次启动用的临时系统](aes/initramfs/) |
| RK3568 | [Buildroot 配置](rk3568-atk/buildroot-external/)和[构建后执行的脚本](rk3568-atk/buildroot-external/post-build.sh) |
| RK3588 | [Ubuntu 软件包清单](rk3588-topeet/ubuntu/packages.list)和 [Buildroot 配置](rk3588-topeet/buildroot-external/) |

[构建代码](../src/forge/rootfs/)负责按板名选取输入，生成文件系统并准备打包。[板级目录](../boards/)仍然保存硬件配置、分区表和镜像布局。模拟器的测试用临时系统由[仿真脚本](../src/sim/build-initramfs.py)从已经生成的文件中提取。

如果以前构建过 RK3568，迁移后请运行 `forge build rootfs --board rk3568-atk --reconfigure`，让 Buildroot 重新读取脚本和配置目录。其他板的构建方法见[板卡教程](../document/tutorial/index.md)。
