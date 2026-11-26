.section .text
.balign 4
.globl user_begin, user_end
user_begin:
  mv sp, a0
  addi sp, sp, -16
  mv s0, a1
  sw s0, 0(sp)
  li s1, 0x40002000
  sw s0, 0(s1)
  li t0, 0
  li t1, 0
1:
  addi t0, t0, 1
  addi t1, t1, 1
  bne t0, t1, 2f
  lw t2, 0(sp)
  bne t2, s0, 2f
  lw t2, 0(s1)
  bne t2, s0, 2f
  sw t0, 4(s1)
  andi t3, t0, 1023
  bnez t3, 1b
  li a7, -1
  ecall
  j 1b
2:
  li a0, 1
  ebreak
user_end:
