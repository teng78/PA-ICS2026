#include <common.h>
#include <fs.h>
#include <syscall.h>
#include <sys/time.h>
#include <proc.h>

#ifndef EXIT_TO_LAUNCHER
# define EXIT_TO_LAUNCHER 1
#endif
#ifndef LAUNCHER
# define LAUNCHER "/bin/nterm"
#endif

int device_gettimeofday(uint64_t *us);

#ifdef HAS_STRACE
static const char *syscall_name(uintptr_t id) {
  switch (id) {
    case SYS_exit:  return "exit";
    case SYS_yield: return "yield";
    case SYS_open:  return "open";
    case SYS_read:  return "read";
    case SYS_write: return "write";
    case SYS_close: return "close";
    case SYS_lseek: return "lseek";
    case SYS_brk:   return "brk";
    case SYS_gettimeofday: return "gettimeofday";
    case SYS_execve: return "execve";
    default:        return "unknown";
  }
}

static void strace_enter(uintptr_t id, uintptr_t arg0,
    uintptr_t arg1, uintptr_t arg2) {
  switch (id) {
    case SYS_exit:
      Log("[strace] exit(status=%d)", (int)arg0);
      break;
    case SYS_yield:
      Log("[strace] yield()");
      break;
    case SYS_open:
      Log("[strace] open(path=%s, flags=0x%x, mode=0x%x)",
          (const char *)arg0, (unsigned int)arg1, (unsigned int)arg2);
      break;
    case SYS_read: {
      const char *name = fs_get_filename((int)arg0);
      if (name != NULL) {
        Log("[strace] read(fd=%u [%s], buf=0x%x, len=%u)",
            (unsigned int)arg0, name, (unsigned int)arg1, (unsigned int)arg2);
      }
      else {
        Log("[strace] read(fd=%u, buf=0x%x, len=%u)",
            (unsigned int)arg0, (unsigned int)arg1, (unsigned int)arg2);
      }
      break;
    }
    case SYS_write: {
      const char *name = fs_get_filename((int)arg0);
      if (name != NULL) {
        Log("[strace] write(fd=%u [%s], buf=0x%x, len=%u)",
            (unsigned int)arg0, name, (unsigned int)arg1, (unsigned int)arg2);
      }
      else {
        Log("[strace] write(fd=%u, buf=0x%x, len=%u)",
            (unsigned int)arg0, (unsigned int)arg1, (unsigned int)arg2);
      }
      break;
    }
    case SYS_close:
      Log("[strace] close(fd=%u)", (unsigned int)arg0);
      break;
    case SYS_lseek: {
      const char *name = fs_get_filename((int)arg0);
      if (name != NULL) {
        Log("[strace] lseek(fd=%u [%s], offset=%d, whence=%u)",
            (unsigned int)arg0, name, (int)arg1, (unsigned int)arg2);
      }
      else {
        Log("[strace] lseek(fd=%u, offset=%d, whence=%u)",
            (unsigned int)arg0, (int)arg1, (unsigned int)arg2);
      }
      break;
    }
    case SYS_brk:
      Log("[strace] brk(addr=0x%x)", (unsigned int)arg0);
      break;
    case SYS_gettimeofday:
      Log("[strace] gettimeofday(tv=0x%x, tz=0x%x)",
          (unsigned int)arg0, (unsigned int)arg1);
      break;
    case SYS_execve:
      Log("[strace] execve(path=%s, argv=0x%x, envp=0x%x)",
          (const char *)arg0, (unsigned int)arg1, (unsigned int)arg2);
      break;
    default:
      Log("[strace] syscall_%u(0x%x, 0x%x, 0x%x)", (unsigned int)id,
          (unsigned int)arg0, (unsigned int)arg1, (unsigned int)arg2);
      break;
  }
}

static void strace_leave(uintptr_t id, intptr_t result) {
  Log("[strace] %s -> %d", syscall_name(id), (int)result);
}
#else
# define strace_enter(id, arg0, arg1, arg2) ((void)0)
# define strace_leave(id, result) ((void)0)
#endif

static void replace_process(const char *path, char *const argv[], char *const envp[]) {
  context_uload(current, path, argv, envp);
  switch_boot_pcb();
  yield();
  panic("Replaced process must not resume");
}

void do_syscall(Context *c) {
  uintptr_t a[4];
  a[0] = c->GPR1;
  a[1] = c->GPR2;
  a[2] = c->GPR3;
  a[3] = c->GPR4;

  strace_enter(a[0], a[1], a[2], a[3]);

  switch (a[0]) {
    case SYS_yield:
      yield();
      c->GPRx = 0;
      break;
    case SYS_exit:
#if EXIT_TO_LAUNCHER
      Log("Program exited with status %d; restarting %s", (int)a[1], LAUNCHER);
      char *argv[] = {LAUNCHER, NULL};
      replace_process(LAUNCHER, argv, NULL);
      panic("Launcher %s returned unexpectedly", LAUNCHER);
#else
      halt((int)a[1]);
#endif
      break;
    case SYS_open:
      c->GPRx = fs_open((const char *)a[1], (int)a[2], (int)a[3]);
      break;
    case SYS_read:
      c->GPRx = fs_read((int)a[1], (void *)a[2], (size_t)a[3]);
      break;
    case SYS_write:
      c->GPRx = fs_write((int)a[1], (const void *)a[2], (size_t)a[3]);
      break;
    case SYS_close:
      c->GPRx = fs_close((int)a[1]);
      break;
    case SYS_lseek:
      c->GPRx = fs_lseek((int)a[1], (size_t)a[2], (int)a[3]);
      break;
    case SYS_brk:
      c->GPRx = mm_brk(a[1]);
      break;
    case SYS_gettimeofday: {
      struct timeval *tv = (struct timeval *)a[1];
      uint64_t us;
      if (tv == NULL || device_gettimeofday(&us) != 0) {
        c->GPRx = (uintptr_t)-1;
      }
      else {
        tv->tv_sec = (time_t)(us / 1000000ull);
        tv->tv_usec = (suseconds_t)(us % 1000000ull);
        c->GPRx = 0;
      }
      break;
    }
    case SYS_execve: {
      int fd = fs_open((const char *)a[1], 0, 0);
      if (fd < 0) { c->GPRx = (uintptr_t)-2; break; }
      fs_close(fd);
      replace_process((const char *)a[1], (char *const *)a[2], (char *const *)a[3]);
      break;
    }
    default: panic("Unhandled syscall ID = %d", a[0]);
  }

  strace_leave(a[0], (intptr_t)c->GPRx);
}
