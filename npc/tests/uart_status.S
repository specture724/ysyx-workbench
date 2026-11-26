.section .text
.global _start
_start:
    lui t0, 0x10000
    addi t0, t0, 4
    lui t1, 0x80010

    # 连续读取 UART 状态，覆盖 LW、LBU、x0 和源目标寄存器相同的情况。
    .rept 64
    lw a0, 0(t0)
    lw a0, 0(t0)
    sw a0, 0(t1)
    lbu a1, 0(t0)
    lbu a1, 0(t0)
    sb a1, 4(t1)
    lw zero, 0(t0)
    lbu zero, 0(t0)
    addi a2, t0, 0
    lw a2, 0(a2)
    addi a3, t0, 0
    lbu a3, 0(a3)
    sw a2, 8(t1)
    sw a3, 12(t1)
    addi t1, t1, 16
    .endr

    lui t0, 0x10000
    addi a1, zero, 85
    sb a1, 0(t0)
    addi a0, zero, 0
    ebreak
