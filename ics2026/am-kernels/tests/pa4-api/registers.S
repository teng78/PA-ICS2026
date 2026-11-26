.section .text
.balign 4
.globl register_roundtrip, registers_after_ecall
register_roundtrip:
  addi sp, sp, -272
  .irp n,1,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31
    sw x\n, (4 * \n)(sp)
  .endr
  .irp n,1,3,4,5,6,7,8,9,10,11,12,13,14,15,16,18,19,20,21,22,23,24,25,26,27,28,29,30,31
    li x\n, 0x5a000000 + \n
  .endr
  li a7, -1
  ecall
registers_after_ecall:
  .irp n,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31
    sw x\n, (128 + 4 * \n)(sp)
  .endr
  // Restore the ABI environment before calling the C snapshot checker.
  .irp n,1,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31
    lw x\n, (4 * \n)(sp)
  .endr
  addi a0, sp, 128
  mv a1, sp
  call check_register_snapshot
  .irp n,1,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31
    lw x\n, (4 * \n)(sp)
  .endr
  addi sp, sp, 272
  ret

.section .text.payload,"ax"
.balign 4
.globl user_begin, user_end, user_loop
user_begin:
  // This test supplies its own entry protocol and user stack; no Navy _start.
  mv sp, a0
  .irp n,1,3,4,5,6,7,8,9,10,11,12,13,14,15,16,18,19,20,21,22,23,24,25,26,27,28,29,30,31
    li x\n, 0x5a000000 + \n
  .endr
  li a7, -1
user_loop:
  ecall
  j user_loop
user_end:
