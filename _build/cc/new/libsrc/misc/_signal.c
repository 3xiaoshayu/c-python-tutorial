// signal and raise.  Nothing comes from outside: the only signals are those that the program sends to itself.
#include "signal.h"
#include "errno.h"
#include "stdio.h"
#include "stdlib.h"
#include "string.h"
#include "unistd.h"

typedef void (*Handler)(int);
extern void (*__on_abort)(int);
static Handler handlers[65];

static const char *const kNames[] = {
  NULL, "Hangup", "Interrupt", "Quit", "Illegal instruction", "Trace/breakpoint trap", "Aborted", "Bus error", "Floating point exception", "Killed",
  "User defined signal 1", "Segmentation fault", "User defined signal 2", "Broken pipe", "Alarm clock", "Terminated", "Stack fault", "Child exited",
  "Continued", "Stopped (signal)", "Stopped", "Stopped (tty input)", "Stopped (tty output)", "Urgent I/O condition", "CPU time limit exceeded",
  "File size limit exceeded", "Virtual timer expired", "Profiling timer expired", "Window changed", "I/O possible", "Power failure", "Bad system call",
};
char *strsignal(int sig) {
  static char s[32];
  if (sig > 0 && sig < (int)(sizeof(kNames) / sizeof(*kNames)))
    return (char*)kNames[sig];
  sprintf(s, sig >= SIGRTMIN && sig <= SIGRTMAX ? "Real-time signal %d" : "Unknown signal %d", sig >= SIGRTMIN && sig <= SIGRTMAX ? sig - SIGRTMIN : sig);
  return s;
}

Handler signal(int sig, Handler f) {
  if (sig < 1 || sig > 64 || sig == SIGKILL || sig == SIGSTOP) {
    errno = EINVAL;
    return SIG_ERR;
  }
  Handler old = handlers[sig];
  handlers[sig] = f;
  if (sig == SIGABRT)
    __on_abort = f == SIG_IGN ? SIG_DFL : f;
  return old;
}

int raise(int sig) {
  if (sig < 0 || sig > 64) {
    errno = EINVAL;
    return -1;
  }
  Handler f = handlers[sig];
  if (sig == 0 || f == SIG_IGN)
    return 0;
  if (f != SIG_DFL) {
    f(sig);
    return 0;
  }
  if (sig == SIGCHLD || sig == SIGCONT || sig == SIGURG || sig == SIGWINCH || (sig >= SIGSTOP && sig <= SIGTTOU))
    return 0;
  fprintf(stderr, "%s\n", strsignal(sig));
  _Exit(128 + sig);
}
int kill(pid_t pid, int sig) {
  if (pid != getpid() && pid != 0) {
    errno = ESRCH;
    return -1;
  }
  return raise(sig);
}
