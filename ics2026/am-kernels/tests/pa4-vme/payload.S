  .section .text.payload,"ax"
  .globl payload_begin, payload_end
  .align 2
payload_begin:
  mv sp, a0
  addi sp, sp, -16
  li t0, 0x40002000
1:
  lw t1, 0(t0)
  addi t1, t1, 1
  sw t1, 0(t0)
  sw t1, 0(sp)
  li a7, -1
  ecall
  lw t2, 0(sp)
  bne t1, t2, 2f
  j 1b
2:
  li a0, 1
  ebreak
payload_end:
