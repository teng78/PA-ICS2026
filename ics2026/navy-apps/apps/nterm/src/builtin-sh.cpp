#define _POSIX_C_SOURCE 200809L
#include <nterm.h>
#include <stdarg.h>
#include <unistd.h>
#include <SDL.h>
#include <stdlib.h>
#include <string.h>

char handle_key(SDL_Event *ev);

static void sh_printf(const char *format, ...) {
  static char buf[256] = {};
  va_list ap;
  va_start(ap, format);
  int len = vsnprintf(buf, 256, format, ap);
  va_end(ap);
  term->write(buf, len);
}

static void sh_banner() {
  sh_printf("Built-in Shell in NTerm (NJU Terminal)\n\n");
}

static void sh_prompt() {
  sh_printf("sh> ");
}

static void sh_handle_cmd(const char *cmd) {
  char line[256];
  size_t len = strcspn(cmd, "\r\n");
  if (len >= sizeof(line)) len = sizeof(line) - 1;
  memcpy(line, cmd, len);
  line[len] = '\0';

  char *save = NULL;
  char *name = strtok_r(line, " \t", &save);
  if (name == NULL) return;
  if (strcmp(name, "echo") == 0) {
    char *text = save;
    while (text != NULL && (*text == ' ' || *text == '\t')) text++;
    sh_printf("%s\n", text == NULL ? "" : text);
    return;
  }

  char *argv[32];
  int argc = 0;
  do {
    if (argc == 31) { sh_printf("too many arguments\n"); return; }
    argv[argc++] = name;
    name = strtok_r(NULL, " \t", &save);
  } while (name != NULL);
  argv[argc] = NULL;
  name = argv[0];
  execvp(name, argv);
  sh_printf("command not found: %s\n", name);
}

void builtin_sh_run() {
  setenv("PATH", "/bin:/usr/bin", 0);
  sh_banner();
  sh_prompt();

  while (1) {
    SDL_Event ev;
    if (SDL_PollEvent(&ev)) {
      if (ev.type == SDL_KEYUP || ev.type == SDL_KEYDOWN) {
        const char *res = term->keypress(handle_key(&ev));
        if (res) {
          sh_handle_cmd(res);
          sh_prompt();
        }
      }
    }
    refresh_terminal();
  }
}
