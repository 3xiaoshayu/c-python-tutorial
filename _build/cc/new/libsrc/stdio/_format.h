#pragma once
#include "stdarg.h"
#include "stddef.h"

typedef void (*PutFn)(void *to, const char *s, size_t n);
extern int _format(PutFn put, void *to, const char *fmt, va_list ap);

typedef struct {
  int (*get)(void *from);           // next character or EOF
  void (*back)(void *from, int c);  // undo the last get
  void *from;
} Source;
extern int _scan(const Source *src, const char *fmt, va_list ap);
