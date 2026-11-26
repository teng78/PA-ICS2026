.section .text
.align 2
.globl user_begin, user_end
user_begin:
  # Ordinary function-style stack use, without a Navy _start or mv sp,a0.
  mv s1, sp
  addi sp, sp, -64
  li s0, 0
1:
  li t0, 0
  li t1, 0x1234abcd
2:
  add t2, sp, t0
  sw t1, 0(t2)
  addi t0, t0, 4
  li t2, 64
  bltu t0, t2, 2b
  li a7, -1
  ecall
  li t0, 0
  li t1, 0x1234abcd
3:
  add t2, sp, t0
  lw a1, 0(t2)
  bne a1, t1, 5f
  addi t0, t0, 4
  li t2, 64
  bltu t0, t2, 3b
  addi s0, s0, 1
  li t0, 128
  bltu s0, t0, 1b
  li a0, 0
  j 6f
5:
  li a0, 1
6:
  li a7, 42
  ecall
7:
  j 7b
user_end:
