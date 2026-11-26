.section .text
.global _start
_start:
    lui t0, 0x20000
    lui t1, 0x80010

    # 重复读取时钟的两个寄存器，并通过 DiffTest 校验每次读取的结果。
    .rept 64
    lw a0, 0(t0)
    lw a0, 0(t0)
    sw a0, 0(t1)
    lw a1, 4(t0)
    sw a1, 4(t1)
    lbu a2, 0(t0)
    sb a2, 8(t1)
    lbu a3, 4(t0)
    sb a3, 12(t1)
    lw zero, 0(t0)
    lbu zero, 4(t0)
    addi a4, t0, 0
    lw a4, 0(a4)
    sw a4, 16(t1)
    addi t1, t1, 20
    .endr

    addi a0, zero, 0
    ebreak
