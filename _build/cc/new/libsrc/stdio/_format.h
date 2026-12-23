#pragma once
#include "stdarg.h"
#include "stddef.h"

typedef void (*PutFn)(void *to, const char *s, size_t n);
extern int _format(PutFn put, void *to, const char *fmt, va_list ap);
extern int _format_wide(PutFn put, void *to, const char *fmt, va_list ap);  // For wprintf: counts characters, not bytes.

extern int __utf8;
extern int __encode(char *s, wchar_t w);
extern int __decode(wchar_t *w, const char *s, size_t n);

typedef struct {
  int (*get)(void *from);           // next character or EOF
  void (*back)(void *from, int c);  // undo the last get
  void *from;
} Source;
extern int _scan(const Source *src, const char *fmt, va_list ap);
