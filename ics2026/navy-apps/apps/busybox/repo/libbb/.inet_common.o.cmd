cmd_libbb/inet_common.o := riscv64-unknown-elf-gcc -Wp,-MD,libbb/.inet_common.o.d  -Iinclude -Ilibbb  -include include/autoconf.h -D_GNU_SOURCE -DNDEBUG  -DBB_VER='"1.32.1"' -U_FORTIFY_SOURCE   -O2 -MMD -I/home/anonymous01/ics2026/navy-apps/apps/busybox/include -I/home/anonymous01/ics2026/navy-apps/libs/compiler-rt/include/ -I/home/anonymous01/ics2026/navy-apps/libs/libc/include/ -I/home/anonymous01/ics2026/navy-apps/libs/libos/include/ -static -D__NAVY__ -D__ISA__=\"riscv32\" -D__ISA_RISCV32__ -fno-asynchronous-unwind-tables -fno-builtin -fno-stack-protector -fno-pic -march=rv64g -mcmodel=medany -march=rv32g -mabi=ilp32   -I/home/anonymous01/ics2026/navy-apps/apps/busybox/include/navy/ -D__GLIBC__ -fdata-sections -ffunction-sections -nostdlib -Wold-style-definition    -DKBUILD_BASENAME='"inet_common"'  -DKBUILD_MODNAME='"inet_common"' -c -o libbb/inet_common.o libbb/inet_common.c

deps_libbb/inet_common.o := \
  libbb/inet_common.c \
    $(wildcard include/config/feature/etc/networks.h) \
    $(wildcard include/config/feature/ipv6.h) \

libbb/inet_common.o: $(deps_libbb/inet_common.o)

$(deps_libbb/inet_common.o):
