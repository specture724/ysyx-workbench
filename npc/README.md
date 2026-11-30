# NPC

NPC 从 `0x80000000` 加载原始 `.bin` 程序，提供 128 MiB 存储器。
SimpleBus 使用 SystemVerilog `interface` 定义 `raddr` 和 `rdata` 信号。
IFU 通过 `master` 端口发送取指地址，内存通过 `slave` 端口在下个周期返回指令。
每个上升沿采样一次地址，返回数据保持一个周期。取指与数据访问共用该存储器。
IFU 在 `IDLE` 和 `WAIT_DATA` 两个状态间交替：`IDLE` 发送当前 PC，保持处理器状态；
`WAIT_DATA` 将返回数据作为有效指令执行，并在周期结束时更新 PC、寄存器和数据内存。
每条指令占用两个周期，DiffTest 仅在指令执行完成后检查状态。
程序通过 `ebreak` 结束执行，`a0` 为零表示成功，其他数值表示失败。

在 NPC 目录执行：

```sh
make run IMG=../ics2026/am-kernels/tests/cpu-tests/build/dummy-minirv-npc.bin
```

使用 `ARGS` 启用指令输出：

```sh
make run IMG=../ics2026/am-kernels/tests/cpu-tests/build/dummy-minirv-npc.bin ARGS="--trace"
```

使用 `diff-test` 启用 emu 参考模型，逐条比较 PC、通用寄存器和写入的存储器。
同样可以通过 `ARGS` 启用指令输出：

```sh
make diff-test IMG=../ics2026/am-kernels/tests/cpu-tests/build/dummy-minirv-npc.bin
```

DiffTest 会将 NPC 从 UART 状态寄存器 `0x10000004` 读到的数值传入参考模型，
由参考模型执行对应的 `lw` 或 `lbu`。运行 UART 状态同步测试：

```sh
make check-uart
```

NPC 使用宿主机的单调时钟计时，单位为微秒。AM 通过 MMIO 读取时钟：
`0x20000000` 返回低 32 位，`0x20000004` 返回高 32 位。
DiffTest 会同步每次读取的地址和数值。运行时钟读取测试：

```sh
make check-timer
```

设置 `AM_HOME` 和 `NPC_HOME` 后，也可以在 cpu-tests 目录编译并运行：

```sh
make ARCH=minirv-npc ALL=dummy run
```

NPC 当前支持 `add`、`addi`、`lui`、`lw`、`lbu`、`sw`、`sb`、`jalr` 和 `ebreak`。
遇到不支持的指令或者存储器地址越界时，模拟器报告错误并返回非零退出状态。
