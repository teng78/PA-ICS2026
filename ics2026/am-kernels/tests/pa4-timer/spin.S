.section .text
.globl spin
spin:
  addi sp, sp, -16
  li t0, 0
  li t1, 0
  li s0, 0x12345678
  li s1, 0x9abcdef0
  sw s0, 0(sp)
  sw s1, 4(sp)
1:
  addi t0, t0, 1
  addi t1, t1, 1
  bne t0, t1, 2f
  lw t2, 0(sp)
  bne t2, s0, 2f
  lw t3, 4(sp)
  bne t3, s1, 2f
  sw t0, 0(a0)
  j 1b
2:
  li a0, 1
  ebreak
