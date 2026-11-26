cmd_libbb/ptr_to_globals.o := riscv64-unknown-elf-gcc -Wp,-MD,libbb/.ptr_to_globals.o.d  -Iinclude -Ilibbb  -include include/autoconf.h -D_GNU_SOURCE -DNDEBUG  -DBB_VER='"1.32.1"' -U_FORTIFY_SOURCE   -O2 -MMD -I/home/anonymous01/ics2026/navy-apps/apps/busybox/include -I/home/anonymous01/ics2026/navy-apps/libs/compiler-rt/include/ -I/home/anonymous01/ics2026/navy-apps/libs/libc/include/ -I/home/anonymous01/ics2026/navy-apps/libs/libos/include/ -static -D__NAVY__ -D__ISA__=\"riscv32\" -D__ISA_RISCV32__ -fno-asynchronous-unwind-tables -fno-builtin -fno-stack-protector -fno-pic -march=rv64g -mcmodel=medany -march=rv32g -mabi=ilp32   -I/home/anonymous01/ics2026/navy-apps/apps/busybox/include/navy/ -D__GLIBC__ -fdata-sections -ffunction-sections -nostdlib -Wold-style-definition    -DKBUILD_BASENAME='"ptr_to_globals"'  -DKBUILD_MODNAME='"ptr_to_globals"' -c -o libbb/ptr_to_globals.o libbb/ptr_to_globals.c

deps_libbb/ptr_to_globals.o := \
  libbb/ptr_to_globals.c \
  /home/anonymous01/ics2026/navy-apps/libs/libc/include/errno.h \
  /home/anonymous01/ics2026/navy-apps/libs/libc/include/sys/errno.h \
  /home/anonymous01/ics2026/navy-apps/libs/libc/include/sys/reent.h \
  /home/anonymous01/ics2026/navy-apps/libs/libc/include/_ansi.h \
  /home/anonymous01/ics2026/navy-apps/libs/libc/include/newlib.h \
  /home/anonymous01/ics2026/navy-apps/libs/libc/include/sys/config.h \
  /home/anonymous01/ics2026/navy-apps/libs/libc/include/machine/ieeefp.h \
  /home/anonymous01/ics2026/navy-apps/libs/libc/include/sys/features.h \
  /home/anonymous01/ics2026/navy-apps/libs/libc/include/_newlib_version.h \
  /usr/lib/gcc/riscv64-unknown-elf/10.2.0/include/stddef.h \
  /home/anonymous01/ics2026/navy-apps/libs/libc/include/sys/_types.h \
  /home/anonymous01/ics2026/navy-apps/libs/libc/include/machine/_types.h \
  /home/anonymous01/ics2026/navy-apps/libs/libc/include/machine/_default_types.h \
  /home/anonymous01/ics2026/navy-apps/libs/libc/include/sys/lock.h \

libbb/ptr_to_globals.o: $(deps_libbb/ptr_to_globals.o)

$(deps_libbb/ptr_to_globals.o):
