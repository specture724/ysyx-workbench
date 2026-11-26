.section .text
.global _start
_start:
    lui t0, %hi(patched)
    addi t0, t0, %lo(patched)
    addi t1, zero, 0x513
    sw t1, 0(t0)
    jalr ra, 0(t0)
    ebreak

patched:
    addi a0, zero, 1
    jalr zero, 0(ra)
