#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

extern char **environ;
static volatile int zero_data[4096];

int main(int argc, char *argv[], char *envp[]) {
  assert(argv[argc] == NULL);
  assert(environ == envp);
  for (int i = 0; i < 4096; i++) assert(zero_data[i] == 0);
  zero_data[0] = 123;
  if (argc == 0) {
    assert(argv[0] == NULL && envp[0] == NULL);
    puts("PA4_RUNTIME_PASS: arguments, environment, ENOENT, NULL vectors, BSS, exec replacement");
    return 0;
  }
  if (argc == 4) {
    assert(strcmp(argv[0], "/bin/pa4-runtime") == 0);
    assert(strcmp(argv[1], "arguments") == 0);
    assert(strcmp(argv[2], "") == 0 && strcmp(argv[3], "tail") == 0);
    assert(strcmp(getenv("PA4_MARK"), "environment survives exec") == 0);
    assert(strcmp(getenv("PATH"), "/bin:/usr/bin") == 0);
    assert(envp[2] == NULL);
    execve("/bin/pa4-runtime", NULL, NULL);
    assert(0);
  }
  assert(argc == 1 && strcmp(argv[0], "/bin/pa4-runtime") == 0);
  errno = 0;
  assert(execve("/bin/no-such-pa4-program", NULL, NULL) == -1 && errno == ENOENT);
  char *next[] = {"/bin/pa4-runtime", "arguments", "", "tail", NULL};
  char *env[] = {"PA4_MARK=environment survives exec", "PATH=/bin:/usr/bin", NULL};
  execve(next[0], next, env);
  assert(0);
}
