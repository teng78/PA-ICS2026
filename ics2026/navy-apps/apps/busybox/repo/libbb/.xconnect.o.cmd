cmd_libbb/xconnect.o := riscv64-unknown-elf-gcc -Wp,-MD,libbb/.xconnect.o.d  -Iinclude -Ilibbb  -include include/autoconf.h -D_GNU_SOURCE -DNDEBUG  -DBB_VER='"1.32.1"' -U_FORTIFY_SOURCE   -O2 -MMD -I/home/anonymous01/ics2026/navy-apps/apps/busybox/include -I/home/anonymous01/ics2026/navy-apps/libs/compiler-rt/include/ -I/home/anonymous01/ics2026/navy-apps/libs/libc/include/ -I/home/anonymous01/ics2026/navy-apps/libs/libos/include/ -static -D__NAVY__ -D__ISA__=\"riscv32\" -D__ISA_RISCV32__ -fno-asynchronous-unwind-tables -fno-builtin -fno-stack-protector -fno-pic -march=rv64g -mcmodel=medany -march=rv32g -mabi=ilp32   -I/home/anonymous01/ics2026/navy-apps/apps/busybox/include/navy/ -D__GLIBC__ -fdata-sections -ffunction-sections -nostdlib -Wold-style-definition    -DKBUILD_BASENAME='"xconnect"'  -DKBUILD_MODNAME='"xconnect"' -c -o libbb/xconnect.o libbb/xconnect.c

deps_libbb/xconnect.o := \
  libbb/xconnect.c \
    $(wildcard include/config/ifplugd.h) \
    $(wildcard include/config/feature/mdev/daemon.h) \
    $(wildcard include/config/uevent.h) \
    $(wildcard include/config/feature/clean/up.h) \
    $(wildcard include/config/feature/ipv6.h) \
    $(wildcard include/config/feature/unix/local.h) \
    $(wildcard include/config/feature/prefer/ipv4/address.h) \

libbb/xconnect.o: $(deps_libbb/xconnect.o)

$(deps_libbb/xconnect.o):
