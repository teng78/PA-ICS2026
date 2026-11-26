cmd_libbb/perror_nomsg_and_die.o := riscv64-unknown-elf-gcc -Wp,-MD,libbb/.perror_nomsg_and_die.o.d  -Iinclude -Ilibbb  -include include/autoconf.h -D_GNU_SOURCE -DNDEBUG  -DBB_VER='"1.32.1"' -U_FORTIFY_SOURCE   -O2 -MMD -I/home/anonymous01/ics2026/navy-apps/apps/busybox/include -I/home/anonymous01/ics2026/navy-apps/libs/compiler-rt/include/ -I/home/anonymous01/ics2026/navy-apps/libs/libc/include/ -I/home/anonymous01/ics2026/navy-apps/libs/libos/include/ -static -D__NAVY__ -D__ISA__=\"riscv32\" -D__ISA_RISCV32__ -fno-asynchronous-unwind-tables -fno-builtin -fno-stack-protector -fno-pic -march=rv64g -mcmodel=medany -march=rv32g -mabi=ilp32   -I/home/anonymous01/ics2026/navy-apps/apps/busybox/include/navy/ -D__GLIBC__ -fdata-sections -ffunction-sections -nostdlib -Wold-style-definition    -DKBUILD_BASENAME='"perror_nomsg_and_die"'  -DKBUILD_MODNAME='"perror_nomsg_and_die"' -c -o libbb/perror_nomsg_and_die.o libbb/perror_nomsg_and_die.c

deps_libbb/perror_nomsg_and_die.o := \
  libbb/perror_nomsg_and_die.c \
  include/platform.h \
    $(wildcard include/config/werror.h) \
    $(wildcard include/config/big/endian.h) \
    $(wildcard include/config/little/endian.h) \
    $(wildcard include/config/nommu.h) \
  /home/anonymous01/ics2026/navy-apps/libs/libc/include/limits.h \
  /home/anonymous01/ics2026/navy-apps/libs/libc/include/newlib.h \
  /home/anonymous01/ics2026/navy-apps/libs/libc/include/sys/cdefs.h \
  /home/anonymous01/ics2026/navy-apps/libs/libc/include/machine/_default_types.h \
  /home/anonymous01/ics2026/navy-apps/libs/libc/include/sys/features.h \
  /home/anonymous01/ics2026/navy-apps/libs/libc/include/_newlib_version.h \
  /usr/lib/gcc/riscv64-unknown-elf/10.2.0/include/stddef.h \
  /home/anonymous01/ics2026/navy-apps/libs/libc/include/sys/syslimits.h \
  /usr/lib/gcc/riscv64-unknown-elf/10.2.0/include-fixed/limits.h \
  /home/anonymous01/ics2026/navy-apps/apps/busybox/include/navy/byteswap.h \
  /home/anonymous01/ics2026/navy-apps/apps/busybox/include/navy/endian.h \
  /home/anonymous01/ics2026/navy-apps/libs/libc/include/machine/endian.h \
  /home/anonymous01/ics2026/navy-apps/libs/libc/include/sys/_types.h \
  /home/anonymous01/ics2026/navy-apps/libs/libc/include/sys/config.h \
  /home/anonymous01/ics2026/navy-apps/libs/libc/include/machine/ieeefp.h \
  /home/anonymous01/ics2026/navy-apps/libs/libc/include/machine/_types.h \
  /home/anonymous01/ics2026/navy-apps/libs/libc/include/machine/_endian.h \
  /home/anonymous01/ics2026/navy-apps/libs/libc/include/stdint.h \
  /home/anonymous01/ics2026/navy-apps/libs/libc/include/sys/_intsup.h \
  /home/anonymous01/ics2026/navy-apps/libs/libc/include/sys/_stdint.h \
  /usr/lib/gcc/riscv64-unknown-elf/10.2.0/include/stdbool.h \
  /home/anonymous01/ics2026/navy-apps/apps/busybox/include/navy/features.h \
  /home/anonymous01/ics2026/navy-apps/libs/libc/include/unistd.h \
  /home/anonymous01/ics2026/navy-apps/libs/libc/include/sys/unistd.h \
  /home/anonymous01/ics2026/navy-apps/libs/libc/include/_ansi.h \
  /home/anonymous01/ics2026/navy-apps/libs/libc/include/sys/types.h \
  /home/anonymous01/ics2026/navy-apps/libs/libc/include/sys/select.h \
  /home/anonymous01/ics2026/navy-apps/libs/libc/include/sys/_sigset.h \
  /home/anonymous01/ics2026/navy-apps/libs/libc/include/sys/_timeval.h \
  /home/anonymous01/ics2026/navy-apps/libs/libc/include/sys/timespec.h \
  /home/anonymous01/ics2026/navy-apps/libs/libc/include/sys/_timespec.h \
  /home/anonymous01/ics2026/navy-apps/libs/libc/include/sys/_pthreadtypes.h \
  /home/anonymous01/ics2026/navy-apps/libs/libc/include/sys/sched.h \
  /home/anonymous01/ics2026/navy-apps/libs/libc/include/machine/types.h \

libbb/perror_nomsg_and_die.o: $(deps_libbb/perror_nomsg_and_die.o)

$(deps_libbb/perror_nomsg_and_die.o):
