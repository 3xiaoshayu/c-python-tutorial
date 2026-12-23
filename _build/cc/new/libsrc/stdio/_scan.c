// scanf and its relatives. One character of look-ahead, as the C standard asks for.
#include "stdio.h"
#include "ctype.h"
#include "stdbool.h"
#include "stdint.h"
#include "string.h"
#include "./_format.h"

__attribute__((import_module("js"), import_name("@number")))
extern double _number(const char *s, int n);

typedef struct { const Source *src; int read; int left; } In;  // left: how many characters this item may still take

static int next(In *in) {
  if (in->left == 0)
    return -2;  // width used up
  int c = in->src->get(in->src->from);
  if (c == EOF)
    return EOF;
  ++in->read;
  --in->left;
  return c;
}

static void undo(In *in, int c) {
  if (c < 0)
    return;
  in->src->back(in->src->from, c);
  --in->read;
  ++in->left;
}

static int digit(int c) {
  return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'z' ? c - 'a' + 10 : c >= 'A' && c <= 'Z' ? c - 'A' + 10 : 99;
}

// %ls: the bytes are put together to characters.
typedef struct { wchar_t *p; char b[4]; int n; } Wide;
static bool add(Wide *w, int c) {
  wchar_t v;
  w->b[w->n++] = c;
  int r = __decode(&v, w->b, w->n);
  if (r == -2)
    return false;
  if (r > 0 && w->p != NULL)
    *w->p++ = v;
  w->n = 0;
  return true;
}

int _scan(const Source *src, const char *fmt, va_list ap) {
  In in = {src, 0, -1};
  int done = 0;
  for (; *fmt != '\0'; ++fmt) {
    if (isspace((unsigned char)*fmt)) {
      int c;
      in.left = -1;
      while (isspace(c = next(&in)))
        ;
      undo(&in, c);
      continue;
    }
    if (*fmt != '%') {
      in.left = -1;
      int c = next(&in);
      if (c == EOF)
        return done > 0 ? done : EOF;
      if (c != (unsigned char)*fmt) {
        undo(&in, c);
        return done;
      }
      continue;
    }

    ++fmt;
    bool keep = true;
    if (*fmt == '*') { keep = false; ++fmt; }
    int width = 0;
    for (; *fmt >= '0' && *fmt <= '9'; ++fmt)
      width = width * 10 + (*fmt - '0');
    int size = 0;
    for (;; ++fmt) {
      if      (*fmt == 'h') --size;
      else if (*fmt == 'l') ++size;
      else if (*fmt == 'L' || *fmt == 'j' || *fmt == 'q') size = 2;
      else if (*fmt == 'z' || *fmt == 't') size = 1;
      else break;
    }

    int conv = *fmt, c = 0;
    if (conv == '\0')
      return done;
    if (conv == 'n') {
      if (keep) {
        void *p = va_arg(ap, void*);
        if (size >= 2) *(long long*)p = in.read;
        else if (size == -1) *(short*)p = in.read;
        else if (size <= -2) *(signed char*)p = in.read;
        else *(int*)p = in.read;
      }
      continue;
    }
    if (conv != 'c' && conv != '[') {  // these two do not skip blanks
      in.left = -1;
      while (isspace(c = next(&in)))
        ;
      if (c == EOF)
        return done > 0 ? done : EOF;
      undo(&in, c);
    }
    in.left = width > 0 ? width : conv == 'c' ? 1 : -1;

    switch (conv) {
    case '%':
      c = next(&in);
      if (c != '%') { undo(&in, c); return done; }
      continue;

    case 'd': case 'i': case 'u': case 'x': case 'X': case 'o': case 'p':
      {
        int base = conv == 'o' ? 8 : conv == 'x' || conv == 'X' || conv == 'p' ? 16 : conv == 'i' ? 0 : 10;
        bool neg = false, any = false, over = false;
        uint64_t u = 0;
        c = next(&in);
        if (c == '-' || c == '+') { neg = c == '-'; c = next(&in); }
        if (c == '0' && (base == 0 || base == 16)) {
          any = true;
          c = next(&in);
          if (c == 'x' || c == 'X') { base = 16; c = next(&in); }
          else if (base == 0) base = 8;
        }
        if (base == 0) base = 10;
        for (; c >= 0 && digit(c) < base; c = next(&in)) {
          any = true;
          if (u > (UINT64_MAX - digit(c)) / base) over = true;
          u = u * base + digit(c);
        }
        undo(&in, c);
        if (!any)
          return c == EOF && done == 0 && in.read == 0 ? EOF : done;
        if (conv == 'd' || conv == 'i') {  // too large: the largest number there is, like strtol
          if (over || u > (uint64_t)INT64_MAX + (neg ? 1 : 0)) { u = neg ? (uint64_t)INT64_MAX + 1 : INT64_MAX; }
          else if (neg) u = -u;
          if (neg && u == (uint64_t)INT64_MAX + 1) u = (uint64_t)INT64_MAX + 1;
        } else {
          if (over) u = UINT64_MAX;
          else if (neg) u = -u;
        }
        if (keep) {
          void *p = va_arg(ap, void*);
          if (conv == 'p') *(uint32_t*)p = u;
          else if (size >= 2) *(uint64_t*)p = u;
          else if (size == -1) *(unsigned short*)p = u;
          else if (size <= -2) *(unsigned char*)p = u;
          else *(uint32_t*)p = u;  // int and long have four bytes here
          ++done;
        }
      }
      break;

    case 'f': case 'F': case 'e': case 'E': case 'g': case 'G': case 'a': case 'A':
      {
        char text[400];
        int n = 0;
        bool any = false;
#define TAKE  do { if (n < (int)sizeof(text) - 1) text[n++] = c; c = next(&in); } while (0)
        c = next(&in);
        if (c == '-' || c == '+') TAKE;
        if (tolower(c) == 'i' || tolower(c) == 'n') {
          const char *word = tolower(c) == 'i' ? "infinity" : "nan";
          int k = 0;
          while (word[k] != '\0' && c > 0 && tolower(c) == word[k]) { TAKE; ++k; }
          undo(&in, c);
          if (k != 3 && k != 8)
            return done;
          text[n] = '\0';
        } else {
          while (c >= '0' && c <= '9') { any = true; TAKE; }
          if (c == '.') {
            TAKE;
            while (c >= '0' && c <= '9') { any = true; TAKE; }
          }
          if (any && (c == 'e' || c == 'E')) {
            int before = n;
            TAKE;
            if (c == '-' || c == '+') TAKE;
            bool exp = false;
            while (c >= '0' && c <= '9') { exp = true; TAKE; }
            if (!exp) n = before;  // glibc reads 1e as 1
          }
          undo(&in, c);
          if (!any)
            return done;
        }
        if (keep) {
          double v = _number(text, n);
          if (size == 0) *va_arg(ap, float*) = v;
          else *va_arg(ap, double*) = v;
          ++done;
        }
      }
      break;

    case 'c':
      {
        char *p = keep ? va_arg(ap, char*) : NULL;
        int n = 0;
        if (size > 0) {
          for (Wide w = {.p = (wchar_t*)p}; n < (width > 0 ? width : 1); ++n) {
            in.left = -1;
            while ((c = next(&in)) >= 0 && !add(&w, c))
              ;
            if (c < 0)
              break;
          }
        }
        while (size <= 0 && (c = next(&in)) >= 0) {
          if (p != NULL) *p++ = c;
          ++n;
        }
        if (n == 0)
          return done > 0 ? done : EOF;
        if (keep) ++done;
      }
      break;

    case 's': case '[':
      {
        bool set[256];
        if (conv == 's') {
          for (int i = 0; i < 256; ++i) set[i] = !isspace(i);
        } else {
          bool not = fmt[1] == '^';
          if (not) ++fmt;
          memset(set, not, sizeof(set));
          const unsigned char *f = (const unsigned char*)fmt + 1;
          do {
            if (*f == '\0') return done;
            if (*f == '-' && f > (const unsigned char*)fmt + 1 && f[1] != ']' && f[1] != '\0') {
              for (int i = f[-1]; i <= f[1]; ++i) set[i] = !not;
              ++f;
            } else {
              set[*f] = !not;
            }
          } while (*++f != ']');
          fmt = (const char*)f;
        }
        char *p = keep ? va_arg(ap, char*) : NULL;
        int n = 0;
        Wide w = {.p = size > 0 ? (wchar_t*)p : NULL};
        while ((c = next(&in)) >= 0 && set[c]) {
          if (size > 0) add(&w, c);
          else if (p != NULL) *p++ = c;
          ++n;
        }
        if (w.p != NULL) { *w.p = 0; p = NULL; }
        undo(&in, c);
        if (n == 0)
          return c == EOF && done == 0 ? EOF : done;
        if (p != NULL) *p = '\0';
        if (keep) ++done;
      }
      break;

    default:
      return done;
    }
  }
  return done;
}
