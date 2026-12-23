#include "stdlib.h"
#include "errno.h"
#include "stdio.h"
#include "string.h"
#include "../_wasm/wasi.h"

// system("pause") and system("cls") belong to Windows; here they do nothing.
int system(const char *command) { (void)command; return 0; }
void (*__on_abort)(int);  // signal(SIGABRT, f)
_Noreturn void abort(void) {
  if (__on_abort != NULL)
    __on_abort(6);
  fprintf(stderr, "Aborted\n");
  _Exit(134);
}
_Noreturn void _Exit(int code) { proc_exit(code); }

static void (*quick[32])(void);
static int quicks;
int at_quick_exit(void (*f)(void)) {
  if (quicks == 32)
    return -1;
  quick[quicks++] = f;
  return 0;
}
_Noreturn void quick_exit(int code) {
  while (quicks > 0)
    quick[--quicks]();
  _Exit(code);
}

extern char **environ;
static int put(char *text, size_t len) {  // NAME=value; len: how long the name is
  int n = 0, at = -1;
  for (; environ != NULL && environ[n] != NULL; ++n) {
    if (strncmp(environ[n], text, len) == 0 && environ[n][len] == '=')
      at = n;
  }
  if (at >= 0) {
    environ[at] = text;
    return 0;
  }
  char **more = malloc(sizeof(*more) * (n + 2));
  if (more == NULL)
    return -1;
  for (int i = 0; i < n; ++i)
    more[i] = environ[i];
  more[n] = text;
  more[n + 1] = NULL;
  environ = more;
  return 0;
}
int setenv(const char *name, const char *value, int overwrite) {
  if (name == NULL || *name == '\0' || strchr(name, '=') != NULL) {
    errno = EINVAL;
    return -1;
  }
  if (!overwrite && getenv(name) != NULL)
    return 0;
  size_t len = strlen(name);
  char *text = malloc(len + strlen(value) + 2);
  if (text == NULL)
    return -1;
  sprintf(text, "%s=%s", name, value);
  return put(text, len);
}
int unsetenv(const char *name) {
  size_t len = strlen(name);
  for (char **p = environ; p != NULL && *p != NULL; ) {
    if (strncmp(*p, name, len) == 0 && (*p)[len] == '=') {
      for (char **q = p; (*q = q[1]) != NULL; ++q)
        ;
    } else {
      ++p;
    }
  }
  return 0;
}
int putenv(char *text) {
  char *eq = strchr(text, '=');
  return eq == NULL ? unsetenv(text) : put(text, eq - text);
}
int posix_memalign(void **p, size_t align, size_t size) {
  if (align < sizeof(void*) || (align & (align - 1)) != 0)
    return EINVAL;
  void *q = aligned_alloc(align, size);
  if (q == NULL)
    return ENOMEM;
  *p = q;
  return 0;
}
int select(int n, fd_set *r, fd_set *w, fd_set *e, struct timeval *timeout) {
  (void)n; (void)r; (void)w; (void)e; (void)timeout;
  errno = ENOSYS;
  return -1;
}
div_t div(int a, int b) { div_t r; r.quot = a / b; r.rem = a % b; return r; }
ldiv_t ldiv(long a, long b) { ldiv_t r; r.quot = a / b; r.rem = a % b; return r; }
lldiv_t lldiv(long long a, long long b) { lldiv_t r; r.quot = a / b; r.rem = a % b; return r; }
