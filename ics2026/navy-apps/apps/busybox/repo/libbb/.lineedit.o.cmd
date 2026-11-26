cmd_libbb/lineedit.o := riscv64-unknown-elf-gcc -Wp,-MD,libbb/.lineedit.o.d  -Iinclude -Ilibbb  -include include/autoconf.h -D_GNU_SOURCE -DNDEBUG  -DBB_VER='"1.32.1"' -U_FORTIFY_SOURCE   -O2 -MMD -I/home/anonymous01/ics2026/navy-apps/apps/busybox/include -I/home/anonymous01/ics2026/navy-apps/libs/compiler-rt/include/ -I/home/anonymous01/ics2026/navy-apps/libs/libc/include/ -I/home/anonymous01/ics2026/navy-apps/libs/libos/include/ -static -D__NAVY__ -D__ISA__=\"riscv32\" -D__ISA_RISCV32__ -fno-asynchronous-unwind-tables -fno-builtin -fno-stack-protector -fno-pic -march=rv64g -mcmodel=medany -march=rv32g -mabi=ilp32   -I/home/anonymous01/ics2026/navy-apps/apps/busybox/include/navy/ -D__GLIBC__ -fdata-sections -ffunction-sections -nostdlib -Wold-style-definition    -DKBUILD_BASENAME='"lineedit"'  -DKBUILD_MODNAME='"lineedit"' -c -o libbb/lineedit.o libbb/lineedit.c

deps_libbb/lineedit.o := \
  libbb/lineedit.c \
    $(wildcard include/config/feature/editing.h) \
    $(wildcard include/config/feature/tab/completion.h) \
    $(wildcard include/config/feature/username/completion.h) \
    $(wildcard include/config/username/or/homedir.h) \
    $(wildcard include/config/feature/editing/fancy/prompt.h) \
    $(wildcard include/config/unicode/support.h) \
    $(wildcard include/config/feature/editing/vi.h) \
    $(wildcard include/config/unicode/preserve/broken.h) \
    $(wildcard include/config/feature/editing/max/len.h) \
    $(wildcard include/config/feature/editing/winch.h) \
    $(wildcard include/config/feature/editing/ask/terminal.h) \
    $(wildcard include/config/unicode/combining/wchars.h) \
    $(wildcard include/config/unicode/wide/wchars.h) \
    $(wildcard include/config/last/supported/wchar.h) \
    $(wildcard include/config/subst/wchar.h) \
    $(wildcard include/config/feature/sh/standalone.h) \
    $(wildcard include/config/feature/editing/savehistory.h) \
    $(wildcard include/config/feature/editing/save/on/exit.h) \
    $(wildcard include/config/unicode/bidi/support.h) \
    $(wildcard include/config/feature/reverse/search.h) \
  include/busybox.h \
    $(wildcard include/config/feature/prefer/applets.h) \
    $(wildcard include/config/feature/sh/nofork.h) \
    $(wildcard include/config/feature/suid.h) \
    $(wildcard include/config/feature/installer.h) \
    $(wildcard include/config/build/libbusybox.h) \
    $(wildcard include/config/feature/shared/busybox.h) \
  include/libbb.h \
    $(wildcard include/config/feature/shadowpasswds.h) \
    $(wildcard include/config/use/bb/shadow.h) \
    $(wildcard include/config/selinux.h) \
    $(wildcard include/config/feature/utmp.h) \
    $(wildcard include/config/locale/support.h) \
    $(wildcard include/config/use/bb/pwd/grp.h) \
    $(wildcard include/config/lfs.h) \
    $(wildcard include/config/feature/buffers/go/on/stack.h) \
    $(wildcard include/config/feature/buffers/go/in/bss.h) \
    $(wildcard include/config/feature/verbose.h) \
    $(wildcard include/config/feature/etc/services.h) \
    $(wildcard include/config/feature/ipv6.h) \
    $(wildcard include/config/feature/seamless/xz.h) \
    $(wildcard include/config/feature/seamless/lzma.h) \
    $(wildcard include/config/feature/seamless/bz2.h) \
    $(wildcard include/config/feature/seamless/gz.h) \
    $(wildcard include/config/feature/seamless/z.h) \
    $(wildcard include/config/float/duration.h) \
    $(wildcard include/config/feature/check/names.h) \
    $(wildcard include/config/long/opts.h) \
    $(wildcard include/config/feature/pidfile.h) \
    $(wildcard include/config/feature/syslog.h) \
    $(wildcard include/config/feature/syslog/info.h) \
    $(wildcard include/config/warn/simple/msg.h) \
    $(wildcard include/config/feature/individual.h) \
    $(wildcard include/config/ash.h) \
    $(wildcard include/config/sh/is/ash.h) \
    $(wildcard include/config/bash/is/ash.h) \
    $(wildcard include/config/hush.h) \
    $(wildcard include/config/sh/is/hush.h) \
    $(wildcard include/config/bash/is/hush.h) \
    $(wildcard include/config/echo.h) \
    $(wildcard include/config/printf.h) \
    $(wildcard include/config/test.h) \
    $(wildcard include/config/test1.h) \
    $(wildcard include/config/test2.h) \
    $(wildcard include/config/kill.h) \
    $(wildcard include/config/killall.h) \
    $(wildcard include/config/killall5.h) \
    $(wildcard include/config/chown.h) \
    $(wildcard include/config/ls.h) \
    $(wildcard include/config/xxx.h) \
    $(wildcard include/config/route.h) \
    $(wildcard include/config/feature/hwib.h) \
    $(wildcard include/config/desktop.h) \
    $(wildcard include/config/feature/crond/d.h) \
    $(wildcard include/config/feature/setpriv/capabilities.h) \
    $(wildcard include/config/run/init.h) \
    $(wildcard include/config/feature/securetty.h) \
    $(wildcard include/config/pam.h) \
    $(wildcard include/config/use/bb/crypt.h) \
    $(wildcard include/config/feature/adduser/to/group.h) \
    $(wildcard include/config/feature/del/user/from/group.h) \
    $(wildcard include/config/ioctl/hex2str/error.h) \
    $(wildcard include/config/feature/editing/history.h) \
    $(wildcard include/config/pmap.h) \
    $(wildcard include/config/feature/show/threads.h) \
    $(wildcard include/config/feature/ps/additional/columns.h) \
    $(wildcard include/config/feature/topmem.h) \
    $(wildcard include/config/feature/top/smp/process.h) \
    $(wildcard include/config/pgrep.h) \
    $(wildcard include/config/pkill.h) \
    $(wildcard include/config/pidof.h) \
    $(wildcard include/config/sestatus.h) \
    $(wildcard include/config/feature/mtab/support.h) \
    $(wildcard include/config/feature/clean/up.h) \
    $(wildcard include/config/feature/devfs.h) \
  /home/anonymous01/ics2026/navy-apps/apps/busybox/include/navy/lib-navy.h \
  /home/anonymous01/ics2026/navy-apps/libs/libc/include/stdint.h \
  /home/anonymous01/ics2026/navy-apps/libs/libc/include/machine/_default_types.h \
  /home/anonymous01/ics2026/navy-apps/libs/libc/include/sys/features.h \
  /home/anonymous01/ics2026/navy-apps/libs/libc/include/_newlib_version.h \
  /home/anonymous01/ics2026/navy-apps/libs/libc/include/sys/_intsup.h \
  /home/anonymous01/ics2026/navy-apps/libs/libc/include/sys/_stdint.h \
  /home/anonymous01/ics2026/navy-apps/libs/libc/include/unistd.h \
  /home/anonymous01/ics2026/navy-apps/libs/libc/include/sys/unistd.h \
  /home/anonymous01/ics2026/navy-apps/libs/libc/include/_ansi.h \
  /home/anonymous01/ics2026/navy-apps/libs/libc/include/newlib.h \
  /home/anonymous01/ics2026/navy-apps/libs/libc/include/sys/config.h \
  /home/anonymous01/ics2026/navy-apps/libs/libc/include/machine/ieeefp.h \
  /home/anonymous01/ics2026/navy-apps/libs/libc/include/sys/cdefs.h \
  /usr/lib/gcc/riscv64-unknown-elf/10.2.0/include/stddef.h \
  /home/anonymous01/ics2026/navy-apps/libs/libc/include/sys/types.h \
  /home/anonymous01/ics2026/navy-apps/libs/libc/include/machine/_types.h \
  /home/anonymous01/ics2026/navy-apps/libs/libc/include/sys/_types.h \
  /home/anonymous01/ics2026/navy-apps/libs/libc/include/machine/endian.h \
  /home/anonymous01/ics2026/navy-apps/libs/libc/include/machine/_endian.h \
  /home/anonymous01/ics2026/navy-apps/libs/libc/include/sys/select.h \
  /home/anonymous01/ics2026/navy-apps/libs/libc/include/sys/_sigset.h \
  /home/anonymous01/ics2026/navy-apps/libs/libc/include/sys/_timeval.h \
  /home/anonymous01/ics2026/navy-apps/libs/libc/include/sys/timespec.h \
  /home/anonymous01/ics2026/navy-apps/libs/libc/include/sys/_timespec.h \
  /home/anonymous01/ics2026/navy-apps/libs/libc/include/sys/_pthreadtypes.h \
  /home/anonymous01/ics2026/navy-apps/libs/libc/include/sys/sched.h \
  /home/anonymous01/ics2026/navy-apps/libs/libc/include/machine/types.h \
  include/platform.h \
    $(wildcard include/config/werror.h) \
    $(wildcard include/config/big/endian.h) \
    $(wildcard include/config/little/endian.h) \
    $(wildcard include/config/nommu.h) \
  /home/anonymous01/ics2026/navy-apps/libs/libc/include/limits.h \
  /home/anonymous01/ics2026/navy-apps/libs/libc/include/sys/syslimits.h \
  /usr/lib/gcc/riscv64-unknown-elf/10.2.0/include-fixed/limits.h \
  /home/anonymous01/ics2026/navy-apps/apps/busybox/include/navy/byteswap.h \
  /home/anonymous01/ics2026/navy-apps/apps/busybox/include/navy/endian.h \
  /usr/lib/gcc/riscv64-unknown-elf/10.2.0/include/stdbool.h \
  /home/anonymous01/ics2026/navy-apps/apps/busybox/include/navy/features.h \
  /home/anonymous01/ics2026/navy-apps/libs/libc/include/ctype.h \
  /home/anonymous01/ics2026/navy-apps/libs/libc/include/_ansi.h \
  /home/anonymous01/ics2026/navy-apps/libs/libc/include/sys/_locale.h \
  /home/anonymous01/ics2026/navy-apps/libs/libc/include/dirent.h \
  /home/anonymous01/ics2026/navy-apps/libs/libc/include/sys/dirent.h \
  /home/anonymous01/ics2026/navy-apps/libs/libc/include/errno.h \
  /home/anonymous01/ics2026/navy-apps/libs/libc/include/sys/errno.h \
  /home/anonymous01/ics2026/navy-apps/libs/libc/include/sys/reent.h \
  /home/anonymous01/ics2026/navy-apps/libs/libc/include/sys/lock.h \
  /home/anonymous01/ics2026/navy-apps/libs/libc/include/fcntl.h \
  /home/anonymous01/ics2026/navy-apps/libs/libc/include/sys/fcntl.h \
  /home/anonymous01/ics2026/navy-apps/libs/libc/include/sys/_default_fcntl.h \
  /home/anonymous01/ics2026/navy-apps/libs/libc/include/sys/stat.h \
  /home/anonymous01/ics2026/navy-apps/libs/libc/include/time.h \
  /home/anonymous01/ics2026/navy-apps/libs/libc/include/machine/time.h \
  /home/anonymous01/ics2026/navy-apps/libs/libc/include/sys/time.h \
  /home/anonymous01/ics2026/navy-apps/libs/libc/include/machine/_time.h \
  /home/anonymous01/ics2026/navy-apps/libs/libc/include/inttypes.h \
  /home/anonymous01/ics2026/navy-apps/apps/busybox/include/navy/netdb.h \
  /home/anonymous01/ics2026/navy-apps/libs/libc/include/setjmp.h \
  /home/anonymous01/ics2026/navy-apps/libs/libc/include/machine/setjmp.h \
  /home/anonymous01/ics2026/navy-apps/libs/libc/include/signal.h \
  /home/anonymous01/ics2026/navy-apps/libs/libc/include/sys/signal.h \
  /home/anonymous01/ics2026/navy-apps/libs/libc/include/paths.h \
  /home/anonymous01/ics2026/navy-apps/libs/libc/include/stdio.h \
  /usr/lib/gcc/riscv64-unknown-elf/10.2.0/include/stdarg.h \
  /home/anonymous01/ics2026/navy-apps/libs/libc/include/sys/stdio.h \
  /home/anonymous01/ics2026/navy-apps/libs/libc/include/stdlib.h \
  /home/anonymous01/ics2026/navy-apps/libs/libc/include/machine/stdlib.h \
  /home/anonymous01/ics2026/navy-apps/libs/libc/include/alloca.h \
  /home/anonymous01/ics2026/navy-apps/libs/libc/include/string.h \
  /home/anonymous01/ics2026/navy-apps/libs/libc/include/strings.h \
  /home/anonymous01/ics2026/navy-apps/libs/libc/include/sys/string.h \
  /home/anonymous01/ics2026/navy-apps/libs/libc/include/libgen.h \
  /home/anonymous01/ics2026/navy-apps/apps/busybox/include/navy/poll.h \
  /home/anonymous01/ics2026/navy-apps/apps/busybox/include/navy/sys/ioctl.h \
  /home/anonymous01/ics2026/navy-apps/apps/busybox/include/navy/sys/mman.h \
  /home/anonymous01/ics2026/navy-apps/libs/libc/include/sys/resource.h \
  /home/anonymous01/ics2026/navy-apps/apps/busybox/include/navy/sys/socket.h \
  /home/anonymous01/ics2026/navy-apps/apps/busybox/include/navy/sys/sysmacros.h \
  /home/anonymous01/ics2026/navy-apps/libs/libc/include/sys/wait.h \
  /home/anonymous01/ics2026/navy-apps/libs/libc/include/termios.h \
  /home/anonymous01/ics2026/navy-apps/libs/libc/include/sys/termios.h \
  /home/anonymous01/ics2026/navy-apps/libs/libc/include/sys/param.h \
  /home/anonymous01/ics2026/navy-apps/libs/libc/include/machine/param.h \
  /home/anonymous01/ics2026/navy-apps/libs/libc/include/pwd.h \
  /home/anonymous01/ics2026/navy-apps/libs/libc/include/grp.h \
  /home/anonymous01/ics2026/navy-apps/apps/busybox/include/navy/sys/statfs.h \
  /home/anonymous01/ics2026/navy-apps/apps/busybox/include/navy/arpa/inet.h \
  include/xatonum.h \
  include/applet_metadata.h \
    $(wildcard include/config/install/no/usr.h) \
  include/NUM_APPLETS.h \
  include/unicode.h \
    $(wildcard include/config/unicode/using/locale.h) \
    $(wildcard include/config/feature/check/unicode/in/env.h) \
    $(wildcard include/config/unicode/neutral/table.h) \

libbb/lineedit.o: $(deps_libbb/lineedit.o)

$(deps_libbb/lineedit.o):
