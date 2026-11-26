# NPC

NPC 从 `0x80000000` 加载原始 `.bin` 程序，提供 128 MiB 存储器。
程序通过 `ebreak` 结束执行，`a0` 为零表示成功，其他数值表示失败。

在 NPC 目录执行：

```sh
make run IMG=../ics2026/am-kernels/tests/cpu-tests/build/dummy-minirv-npc.bin
```

使用 `ARGS` 控制指令输出和最大执行周期，默认最多执行 10000000 个周期：

```sh
make run IMG=../ics2026/am-kernels/tests/cpu-tests/build/dummy-minirv-npc.bin ARGS="--trace --max-cycles 1000000"
```

使用 `diff-test` 启用 emu 参考模型，逐条比较 PC、通用寄存器和写入的存储器。
同样可以通过 `ARGS` 设置指令输出和最大执行周期：

```sh
make diff-test IMG=../ics2026/am-kernels/tests/cpu-tests/build/dummy-minirv-npc.bin
```

设置 `AM_HOME` 和 `NPC_HOME` 后，也可以在 cpu-tests 目录编译并运行：

```sh
make ARCH=minirv-npc ALL=dummy run
```

NPC 当前支持 `add`、`addi`、`lui`、`lw`、`lbu`、`sw`、`sb`、`jalr` 和 `ebreak`。
遇到不支持的指令、存储器地址越界或者执行周期超限时，模拟器报告错误并返回非零退出状态。
