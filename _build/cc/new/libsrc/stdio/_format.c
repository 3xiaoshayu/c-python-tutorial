// printf and its relatives, written for the page so that every format prints what gcc on Linux prints.
// Digits of a double are worked out exactly by the page (see core.js: js.digits).
#include "stdio.h"
#include "errno.h"
#include "stdbool.h"
#include "stdint.h"
#include "string.h"
#include "./_format.h"

enum { LEFT = 1, PLUS = 2, SPACE = 4, ALT = 8, ZERO = 16 };

__attribute__((import_module("js"), import_name("@digits")))
extern int _digits(double v, int conv, int prec, int alt, char *buf);

typedef struct { PutFn put; void *to; int total; bool wide; } Out;

// How wide it is: in bytes for printf, in characters for wprintf.
static int extent(const Out *o, const char *s, int n) {
  int chars = 0;
  if (!o->wide)
    return n;
  for (int i = 0; i < n; ++i)
    chars += (s[i] & 0xc0) != 0x80;
  return chars;
}

static void emit(Out *o, const char *s, int n) {
  if (n > 0) { o->put(o->to, s, n); o->total += extent(o, s, n); }
}

static void pad(Out *o, char c, int n) {
  char b[16];
  memset(b, c, sizeof(b));
  for (; n > 0; n -= (int)sizeof(b))
    emit(o, b, n < (int)sizeof(b) ? n : (int)sizeof(b));
}

// sign or 0x, zeros, body, all inside the width
static void field(Out *o, int flags, int width, const char *head, int nhead, int zeros, const char *body, int nbody) {
  int rest = width - nhead - zeros - extent(o, body, nbody);
  if (rest > 0 && (flags & (LEFT | ZERO)) == 0)
    pad(o, ' ', rest);
  emit(o, head, nhead);
  if (rest > 0 && (flags & (LEFT | ZERO)) == ZERO)
    pad(o, '0', rest);
  pad(o, '0', zeros);
  emit(o, body, nbody);
  if (rest > 0 && (flags & LEFT))
    pad(o, ' ', rest);
}

static int number(const char **p) {
  int n = 0;
  for (; **p >= '0' && **p <= '9'; ++*p)
    n = n * 10 + (**p - '0');
  return n;
}

// %ls and %lc
static int wide_field(Out *o, int flags, int width, int prec, const wchar_t *w, int most) {
  int bytes = 0, chars = 0, count = 0;
  char b[4];
  for (; count != most && (most >= 0 || w[count] != 0); ++count) {
    int n = __encode(b, w[count]);
    if (n < 0) {
      if (!o->wide) {
        errno = EILSEQ;
        return -1;
      }
      n = 1;
    }
    if (prec >= 0 && (o->wide ? chars + 1 : bytes + n) > prec)
      break;
    bytes += n;
    ++chars;
  }
  int rest = width - (o->wide ? chars : bytes);
  if (rest > 0 && !(flags & LEFT))
    pad(o, ' ', rest);
  for (int i = 0; i < count; ++i) {
    int n = __encode(b, w[i]);
    emit(o, n < 0 ? "?" : b, n < 0 ? 1 : n);
  }
  if (rest > 0 && (flags & LEFT))
    pad(o, ' ', rest);
  return 0;
}

static void nowhere(void *to, const char *s, size_t n) { (void)to; (void)s; (void)n; }

static int format(Out *o, const char *fmt, va_list ap);

int _format(PutFn put, void *to, const char *fmt, va_list ap) {
  Out out = {put, to, 0, false};
  if (!__utf8 && (strstr(fmt, "ls") != NULL || strstr(fmt, "lc") != NULL)) {  // A character that does not exist: nothing at all is printed.
    Out dry = {nowhere, NULL, 0, false};
    va_list aq;
    va_copy(aq, ap);
    int r = format(&dry, fmt, aq);
    va_end(aq);
    if (r < 0)
      return r;
  }
  return format(&out, fmt, ap);
}

int _format_wide(PutFn put, void *to, const char *fmt, va_list ap) {
  Out out = {put, to, 0, true};
  return format(&out, fmt, ap);
}

static int format(Out *o, const char *fmt, va_list ap) {
  while (*fmt != '\0') {
    const char *s = fmt;
    while (*fmt != '\0' && *fmt != '%')
      ++fmt;
    emit(o, s, (int)(fmt - s));
    if (*fmt == '\0')
      break;
    s = fmt++;

    int flags = 0;
    for (;; ++fmt) {
      if      (*fmt == '-') flags |= LEFT;
      else if (*fmt == '+') flags |= PLUS;
      else if (*fmt == ' ') flags |= SPACE;
      else if (*fmt == '#') flags |= ALT;
      else if (*fmt == '0') flags |= ZERO;
      else break;
    }
    int width, prec = -1;
    if (*fmt == '*') {
      ++fmt;
      width = va_arg(ap, int);
      if (width < 0) { flags |= LEFT; width = -width; }
    } else {
      width = number(&fmt);
    }
    if (*fmt == '.') {
      ++fmt;
      if (*fmt == '*') { ++fmt; prec = va_arg(ap, int); if (prec < 0) prec = -1; }
      else prec = number(&fmt);
    }
    int size = 0;  // -2 hh, -1 h, 0 int, 1 l and friends, 2 ll
    for (;; ++fmt) {
      if      (*fmt == 'h') --size;
      else if (*fmt == 'l') ++size;
      else if (*fmt == 'j' || *fmt == 'q') size = 2;
      else if (*fmt == 'z' || *fmt == 't') size = 1;
      else if (*fmt != 'L') break;
    }

    int c = *fmt;
    char buf[40];
    char head[2];
    int nhead = 0;
    switch (c) {
    case 'd': case 'i': case 'u': case 'x': case 'X': case 'o': case 'p':
      {
        uint64_t u;
        if (c == 'd' || c == 'i') {
          int64_t v = size >= 2 ? va_arg(ap, long long) : size == 1 ? va_arg(ap, long) : va_arg(ap, int);
          if (size == -1) v = (short)v;
          if (size <= -2) v = (signed char)v;
          if (v < 0) head[nhead++] = '-';
          else if (flags & PLUS) head[nhead++] = '+';
          else if (flags & SPACE) head[nhead++] = ' ';
          u = v < 0 ? -(uint64_t)v : (uint64_t)v;
        } else if (c == 'p') {
          u = (uint32_t)va_arg(ap, void*);
          if (u == 0) {
            field(o, flags & LEFT, width, "", 0, 0, "(nil)", 5);
            break;
          }
          flags |= ALT;
          c = 'x';
        } else {
          u = size >= 2 ? va_arg(ap, unsigned long long) : size == 1 ? va_arg(ap, unsigned long) : va_arg(ap, unsigned int);
          if (size == -1) u = (unsigned short)u;
          if (size <= -2) u = (unsigned char)u;
        }
        unsigned base = c == 'o' ? 8 : c == 'x' || c == 'X' ? 16 : 10;
        const char *digit = c == 'X' ? "0123456789ABCDEF" : "0123456789abcdef";
        char *e = buf + sizeof(buf), *p = e;
        if (base == 16 && (flags & ALT) && u != 0) { head[nhead++] = '0'; head[nhead++] = c; }
        for (; u != 0; u /= base)
          *--p = digit[u % base];
        int n = (int)(e - p), zeros;
        if (prec < 0) {
          zeros = n == 0 ? 1 : 0;
        } else {
          zeros = prec > n ? prec - n : 0;
          flags &= ~ZERO;
        }
        if (c == 'o' && (flags & ALT) && zeros == 0)
          zeros = 1;
        field(o, flags, width, head, nhead, zeros, p, n);
      }
      break;
    case 'f': case 'F': case 'e': case 'E': case 'g': case 'G': case 'a': case 'A':
      {
        double v = va_arg(ap, double);
        union { double d; uint64_t u; } bits;
        bits.d = v;
        if (bits.u >> 63) { head[nhead++] = '-'; v = -v; }
        else if (flags & PLUS) head[nhead++] = '+';
        else if (flags & SPACE) head[nhead++] = ' ';
        char text[1200];  // the largest double has 309 digits before the point
        if (prec > 800) prec = 800;
        int n = _digits(v, c, prec, (flags & ALT) != 0, text);
        if (n < 0) { flags &= ~ZERO; n = -n; }  // inf, nan
        field(o, flags, width, head, nhead, 0, text, n);
      }
      break;
    case 'c':
      if (size > 0) {
        wchar_t w = va_arg(ap, int);
        if (wide_field(o, flags, width, -1, &w, 1) < 0)
          return -1;
        break;
      }
      buf[0] = va_arg(ap, int);
      field(o, flags & LEFT, width, "", 0, 0, buf, 1);
      break;
    case 's':
      {
        const char *str = va_arg(ap, const char*);
        if (str == NULL) {
          str = prec < 0 || prec >= 6 ? "(null)" : "";
        } else if (size > 0) {
          if (wide_field(o, flags, width, prec, (const wchar_t*)str, -1) < 0)
            return -1;
          break;
        }
        int n = 0;
        while ((prec < 0 || extent(o, str, n) < prec) && str[n] != '\0')
          ++n;
        while (o->wide && (str[n] & 0xc0) == 0x80)
          ++n;
        field(o, flags & LEFT, width, "", 0, 0, str, n);
      }
      break;
    case 'n':
      {
        void *p = va_arg(ap, void*);
        if (size >= 2) *(long long*)p = o->total;
        else if (size == -1) *(short*)p = o->total;
        else if (size <= -2) *(signed char*)p = o->total;
        else *(int*)p = o->total;
      }
      break;
    case '%':
      emit(o, "%", 1);
      break;
    case '\0':  // a lone % at the end
      return -1;
    default:    // not a conversion: printed as it stands
      emit(o, s, (int)(fmt + 1 - s));
      break;
    }
    ++fmt;
  }
  return o->total;
}
