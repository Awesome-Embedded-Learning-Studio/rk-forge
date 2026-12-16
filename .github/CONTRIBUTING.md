# 参与 rk-forge

如果你第一次跟着教程做实验，遇到一个没解释的名词，或发现某条命令的结果和文中不同，欢迎直接[提问题](https://github.com/Awesome-Embedded-Learning-Studio/rk-forge/issues)。请附上章节链接、使用的系统和实际输出。用到了开发板的话，也请注明型号。

## 修改教材

[入门教材](../document/textbook/index.md)面向只写过一点单片机 C 程序的读者。第一次用到 Linux 命令时，解释在哪里执行、输出中要看哪一行。能在电脑上完成的练习，写清楚需要什么环境。

[板卡教程](../document/tutorial/index.md)按开发板组织。请区分电脑上的运行结果、QEMU 模拟结果和开发板上的实测结果。说明所用版本和复现步骤，附上必要的输出，隐去个人信息。只验证了编译，就写明还没有验证运行结果。

在仓库根目录运行 `pnpm install --frozen-lockfile`，再用 `pnpm dev` 预览。提交前运行 `pnpm build`，从首页检查能否进入修改过的章节并返回目录。

## 修改构建工具或板级配置

- 参考[构建指南](../document/tutorial/boot/build.md)配置环境。用 `forge doctor --board aes` 检查 RK3506B 的依赖，其他板换成 `rk3568-atk` 或 `rk3588-topeet`。
- 板级配置在 `boards/<板名>/board.yaml`。各板专用的补丁放在对应板的 `patches/` 目录，共用补丁放在 `boards/common/patches/`，由各板的清单按相对路径引用。用 `git format-patch` 为每个提交生成独立补丁，保留来源和许可，按应用顺序更新对应的 `series` 清单。请从干净源码验证补丁能依次应用。
- 构建步骤应能在无人值守时运行，失败时返回非零退出码。修改增量构建逻辑时，请验证输入没变时能跳过，输入变化后会重新构建。
- C/C++ 代码按 `.clang-format` 排版。提交信息使用 `type(scope): subject` 格式，通过 `git commit -s` 添加 `Signed-off-by`。
