// Characters with more than one byte: <wchar.h>, <wctype.h>, <locale.h>.  On the outside everything is UTF-8.
#include "wchar.h"
#include "wctype.h"
#include "ctype.h"
#include "errno.h"
#include "limits.h"
#include "locale.h"
#include "stdbool.h"
#include "stdint.h"
#include "stdlib.h"
#include "string.h"
#include "../stdio/_file.h"
#include "../stdio/_format.h"

// ---------------------------------------------------------------- the locale

char *setlocale(int category, const char *name) {
  static char names[8][32] = {"C"};
  static char *now[2] = {names[0], names[0]};  // LC_CTYPE, everything else
  if (category < 0 || category > LC_ALL) {
    errno = EINVAL;
    return NULL;
  }
  if (name == NULL)
    return now[category != LC_CTYPE && category != LC_ALL];
  if (*name == '\0')
    name = "C.UTF-8";
  const char *dot = strchr(name, '.');
  bool utf8 = dot != NULL && (strcasecmp(dot, ".UTF-8") == 0 || strcasecmp(dot, ".UTF8") == 0);
  if ((!utf8 && strcmp(name, "C") != 0 && strcmp(name, "POSIX") != 0) || strlen(name) >= sizeof(names[0]))
    return NULL;
  int i = 0;
  while (names[i][0] != '\0' && strcmp(names[i], name) != 0 && i < 7)
    ++i;
  strcpy(names[i], name);
  if (category == LC_ALL || category == LC_CTYPE) {
    now[0] = names[i];
    __utf8 = utf8;
  }
  if (category != LC_CTYPE)
    now[1] = names[i];
  return names[i];
}
struct lconv *localeconv(void) {
#define NO  CHAR_MAX
  static struct lconv c = {".", "", "", "", "", "", "", "", "", "", NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO, NO};
  return &c;
}

// ---------------------------------------------------------------- one character

size_t __mb_cur_max(void) { return __utf8 ? 6 : 1; }

size_t mbrtowc(wchar_t *restrict pwc, const char *restrict s, size_t n, mbstate_t *restrict state) {
  static mbstate_t own;
  if (state == NULL)
    state = &own;
  if (s == NULL) {
    state->more = 0;
    return 0;
  }
  // What was left over from the last call comes first.
  char b[8];
  int had = state->more, k = had;
  for (int i = 0; i < had; ++i)
    b[i] = state->value >> 8 * i;
  for (size_t i = 0; i < n && k < 4; ++i)
    b[k++] = s[i];
  wchar_t w;
  int r = __decode(&w, b, k);
  if (r == -1) {
    errno = EILSEQ;
    return (size_t)-1;
  }
  if (r == -2) {
    state->more = k;
    state->value = 0;
    for (int i = 0; i < k; ++i)
      state->value |= (unsigned)(unsigned char)b[i] << 8 * i;
    return (size_t)-2;
  }
  state->more = 0;
  if (pwc != NULL)
    *pwc = w;
  return w == 0 ? 0 : (size_t)(r - had);
}
size_t mbrlen(const char *restrict s, size_t n, mbstate_t *restrict state) {
  static mbstate_t own;
  return mbrtowc(NULL, s, n, state != NULL ? state : &own);
}
size_t wcrtomb(char *restrict s, wchar_t wc, mbstate_t *restrict state) {
  char b[4];
  (void)state;
  int n = __encode(s == NULL ? b : s, s == NULL ? 0 : wc);
  if (n < 0)
    errno = EILSEQ;
  return (size_t)n;
}
int mbsinit(const mbstate_t *state) { return state == NULL || state->more == 0; }
int mbtowc(wchar_t *restrict pwc, const char *restrict s, size_t n) {
  wchar_t w;
  if (s == NULL)
    return 0;
  int r = __decode(&w, s, n);
  if (r < 0) {
    errno = EILSEQ;
    return -1;
  }
  if (pwc != NULL)
    *pwc = w;
  return w == 0 ? 0 : r;
}
int mblen(const char *s, size_t n) { return mbtowc(NULL, s, n); }
int wctomb(char *s, wchar_t wc) { return s == NULL ? 0 : (int)wcrtomb(s, wc, NULL); }
wint_t btowc(int c) { return c >= 0 && c < 128 ? (wint_t)c : WEOF; }
int wctob(wint_t c) { return c < 128 ? (int)c : EOF; }

// ---------------------------------------------------------------- strings, there and back

size_t mbsrtowcs(wchar_t *restrict dst, const char **restrict src, size_t n, mbstate_t *restrict state) {
  size_t i = 0;
  const char *s = *src;
  (void)state;
  for (; dst == NULL || i < n; ++i) {
    wchar_t w;
    int r = __decode(&w, s, 4);
    if (r < 0) {
      errno = EILSEQ;
      if (dst != NULL)
        *src = s;
      return (size_t)-1;
    }
    if (dst != NULL)
      dst[i] = w;
    if (w == 0) {
      if (dst != NULL)
        *src = NULL;
      return i;
    }
    s += r;
  }
  *src = s;
  return i;
}
size_t mbstowcs(wchar_t *restrict dst, const char *restrict src, size_t n) { return mbsrtowcs(dst, &src, n, NULL); }
size_t wcsrtombs(char *restrict dst, const wchar_t **restrict src, size_t n, mbstate_t *restrict state) {
  size_t i = 0;
  const wchar_t *s = *src;
  (void)state;
  for (;; ++s) {
    char b[4];
    int k = __encode(b, *s);
    if (k < 0) {
      errno = EILSEQ;
      if (dst != NULL)
        *src = s;
      return (size_t)-1;
    }
    if (dst != NULL) {
      if (i + k > n) {
        *src = s;
        return i;
      }
      memcpy(dst + i, b, k);
    }
    if (*s == 0) {
      if (dst != NULL)
        *src = NULL;
      return i;
    }
    i += k;
  }
}
size_t wcstombs(char *restrict dst, const wchar_t *restrict src, size_t n) { return wcsrtombs(dst, &src, n, NULL); }

// A copy as bytes, to be given back with free.
static char *narrow(const wchar_t *w) {
  size_t n = wcslen(w), k = 0;
  char *s = malloc(4 * n + 1);
  for (size_t i = 0; s != NULL && i < n; ++i) {
    int r = __encode(s + k, w[i]);
    if (r < 0) {  // Not to be shown in this locale.
      s[k] = '?';
      r = 1;
    }
    k += r;
  }
  if (s != NULL)
    s[k] = '\0';
  return s;
}

// ---------------------------------------------------------------- <string.h> with wide characters

size_t wcslen(const wchar_t *s) { size_t n = 0; while (s[n] != 0) ++n; return n; }
wchar_t *wmemcpy(wchar_t *restrict d, const wchar_t *restrict s, size_t n) { return memcpy(d, s, n * sizeof(*d)); }
wchar_t *wmemmove(wchar_t *d, const wchar_t *s, size_t n) { return memmove(d, s, n * sizeof(*d)); }
wchar_t *wmemset(wchar_t *d, wchar_t c, size_t n) { for (size_t i = 0; i < n; ++i) d[i] = c; return d; }
int wmemcmp(const wchar_t *a, const wchar_t *b, size_t n) { for (; n > 0; --n, ++a, ++b) if (*a != *b) return *a < *b ? -1 : 1; return 0; }
wchar_t *wmemchr(const wchar_t *s, wchar_t c, size_t n) { for (; n > 0; --n, ++s) if (*s == c) return (wchar_t*)s; return NULL; }
wchar_t *wcscpy(wchar_t *restrict d, const wchar_t *restrict s) { return wmemcpy(d, s, wcslen(s) + 1); }
wchar_t *wcsncpy(wchar_t *restrict d, const wchar_t *restrict s, size_t n) {
  size_t i = 0;
  for (; i < n && s[i] != 0; ++i)
    d[i] = s[i];
  for (; i < n; ++i)
    d[i] = 0;
  return d;
}
wchar_t *wcscat(wchar_t *restrict d, const wchar_t *restrict s) { wcscpy(d + wcslen(d), s); return d; }
wchar_t *wcsncat(wchar_t *restrict d, const wchar_t *restrict s, size_t n) {
  wchar_t *p = d + wcslen(d);
  for (; n > 0 && *s != 0; --n)
    *p++ = *s++;
  *p = 0;
  return d;
}
int wcsncmp(const wchar_t *a, const wchar_t *b, size_t n) {
  for (; n > 0; --n, ++a, ++b) {
    if (*a != *b)
      return *a < *b ? -1 : 1;
    if (*a == 0)
      break;
  }
  return 0;
}
int wcscmp(const wchar_t *a, const wchar_t *b) { return wcsncmp(a, b, SIZE_MAX); }
int wcscoll(const wchar_t *a, const wchar_t *b) { return wcscmp(a, b); }
wchar_t *wcschr(const wchar_t *s, wchar_t c) {
  for (;; ++s) {
    if (*s == c)
      return (wchar_t*)s;
    if (*s == 0)
      return NULL;
  }
}
wchar_t *wcsrchr(const wchar_t *s, wchar_t c) {
  const wchar_t *found = NULL;
  do {
    if (*s == c)
      found = s;
  } while (*s++ != 0);
  return (wchar_t*)found;
}
size_t wcsspn(const wchar_t *s, const wchar_t *set) { size_t n = 0; while (s[n] != 0 && wcschr(set, s[n]) != NULL) ++n; return n; }
size_t wcscspn(const wchar_t *s, const wchar_t *set) { size_t n = 0; while (s[n] != 0 && wcschr(set, s[n]) == NULL) ++n; return n; }
wchar_t *wcspbrk(const wchar_t *s, const wchar_t *set) { s += wcscspn(s, set); return *s != 0 ? (wchar_t*)s : NULL; }
wchar_t *wcsstr(const wchar_t *s, const wchar_t *what) {
  size_t n = wcslen(what);
  for (;; ++s) {
    if (wcsncmp(s, what, n) == 0)
      return (wchar_t*)s;
    if (*s == 0)
      return NULL;
  }
}
wchar_t *wcstok(wchar_t *restrict s, const wchar_t *restrict set, wchar_t **restrict rest) {
  if (s == NULL)
    s = *rest;
  if (s == NULL)
    return NULL;
  s += wcsspn(s, set);
  if (*s == 0) {
    *rest = NULL;
    return NULL;
  }
  wchar_t *e = s + wcscspn(s, set);
  *rest = *e != 0 ? e + 1 : NULL;
  *e = 0;
  return s;
}

// Numbers are made of ASCII: as many bytes as characters.
#define NUMBER(type, name, work)                                   \
  {                                                                \
    char *b = narrow(s), *e;                                       \
    type r = work;                                                 \
    if (end != NULL)                                               \
      *end = (wchar_t*)s + (e - b);                                \
    free(b);                                                       \
    return r;                                                      \
  }
long wcstol(const wchar_t *restrict s, wchar_t **restrict end, int base) NUMBER(long, wcstol, strtol(b, &e, base))
unsigned long wcstoul(const wchar_t *restrict s, wchar_t **restrict end, int base) NUMBER(unsigned long, wcstoul, strtoul(b, &e, base))
long long wcstoll(const wchar_t *restrict s, wchar_t **restrict end, int base) NUMBER(long long, wcstoll, strtoll(b, &e, base))
unsigned long long wcstoull(const wchar_t *restrict s, wchar_t **restrict end, int base) NUMBER(unsigned long long, wcstoull, strtoull(b, &e, base))
double wcstod(const wchar_t *restrict s, wchar_t **restrict end) NUMBER(double, wcstod, strtod(b, &e))

// ---------------------------------------------------------------- kinds of characters

__attribute__((import_module("js"), import_name("@letter"))) extern int js_letter(int c, int what);  // what: aulps, A U
#define KIND(name, plain, what) \
  int name(wint_t c) { return c < 128 ? plain(c) != 0 : __utf8 && c != WEOF && js_letter(c, what) != 0; }
KIND(iswalpha, isalpha, 'a')
KIND(iswalnum, isalnum, 'a')
KIND(iswupper, isupper, 'u')
KIND(iswlower, islower, 'l')
KIND(iswpunct, ispunct, 'p')
KIND(iswspace, isspace, 's')
KIND(iswprint, isprint, 'v')
KIND(iswgraph, isgraph, 'g')
KIND(iswblank, isblank, 's')
KIND(iswcntrl, iscntrl, 'c')
int iswdigit(wint_t c) { return c < 128 && isdigit(c); }
int iswxdigit(wint_t c) { return c < 128 && isxdigit(c); }
wint_t towupper(wint_t c) { return c < 128 ? (wint_t)toupper(c) : __utf8 && c != WEOF ? (wint_t)js_letter(c, 'U') : c; }
wint_t towlower(wint_t c) { return c < 128 ? (wint_t)tolower(c) : __utf8 && c != WEOF ? (wint_t)js_letter(c, 'L') : c; }

// ---------------------------------------------------------------- input and output

// A stream is for bytes or for wide characters, as the first thing done with it decides.
int fwide(FILE *fp, int mode) {
  if (!(fp->flag & (FF_WIDE | FF_BYTES)) && mode != 0)
    fp->flag |= mode > 0 ? FF_WIDE : FF_BYTES;
  return fp->flag & FF_WIDE ? 1 : fp->flag & FF_BYTES ? -1 : 0;
}

wint_t fgetwc(FILE *fp) {
  char b[4];
  int n = 0;
  if (fwide(fp, 1) < 0)
    return WEOF;
  if (fp->unget_wide != 0) {
    wint_t c = fp->unget_wide - 1;
    fp->unget_wide = 0;
    return c;
  }
  for (;;) {
    int c = fgetc(fp);
    if (c == EOF)
      return WEOF;
    b[n++] = c;
    wchar_t w;
    int r = __decode(&w, b, n);
    if (r > 0)
      return w;
    if (r == -1) {
      errno = EILSEQ;
      fp->flag |= FF_ERROR;
      return WEOF;
    }
  }
}
wint_t getwc(FILE *fp) { return fgetwc(fp); }
wint_t getwchar(void) { return fgetwc(stdin); }
wint_t ungetwc(wint_t c, FILE *fp) {
  if (c == WEOF)
    return WEOF;
  fp->unget_wide = c + 1;
  fp->flag &= ~FF_EOF;
  return c;
}
wchar_t *fgetws(wchar_t *restrict s, int n, FILE *restrict fp) {
  int i = 0;
  while (i < n - 1) {
    wint_t c = fgetwc(fp);
    if (c == WEOF)
      break;
    s[i++] = c;
    if (c == L'\n')
      break;
  }
  if (i == 0)
    return NULL;
  s[i] = 0;
  return s;
}

static void put(void *to, const char *s, size_t n) {
  FILE *fp = to;
  fp->flag ^= FF_WIDE;  // Now its bytes may be written.
  fp->iof->write(fp, s, n);
  fp->flag = (fp->flag | FF_WIDE) & ~FF_BYTES;
}
wint_t fputwc(wchar_t c, FILE *fp) {
  char b[4];
  int n = __encode(b, c);
  if (fwide(fp, 1) < 0)
    return WEOF;
  if (n < 0)
    b[0] = '?';
  put(fp, b, n < 0 ? 1 : n);
  return c;
}
wint_t putwc(wchar_t c, FILE *fp) { return fputwc(c, fp); }
wint_t putwchar(wchar_t c) { return fputwc(c, stdout); }
int fputws(const wchar_t *restrict s, FILE *restrict fp) {
  for (; *s != 0; ++s)
    if (fputwc(*s, fp) == WEOF)
      return -1;
  return 1;
}

int vfwprintf(FILE *restrict fp, const wchar_t *restrict fmt, va_list ap) {
  if (fwide(fp, 1) < 0)
    return -1;
  char *f = narrow(fmt);
  int r = f == NULL ? -1 : _format_wide(put, fp, f, ap);
  free(f);
  return r;
}
typedef struct { char *s; size_t n, room; } Text;
static void collect(void *to, const char *s, size_t n) {
  Text *t = to;
  if (t->n + n + 1 > t->room) {
    size_t room = 2 * (t->room + n + 32);
    char *p = realloc(t->s, room);
    if (p == NULL)
      return;
    t->s = p;
    t->room = room;
  }
  memcpy(t->s + t->n, s, n);
  t->n += n;
}
int vswprintf(wchar_t *restrict s, size_t n, const wchar_t *restrict fmt, va_list ap) {
  Text t = {NULL, 0, 0};
  char *f = narrow(fmt);
  int r = _format_wide(collect, &t, f, ap);
  free(f);
  size_t i = 0;
  for (size_t k = 0; r >= 0 && k < t.n && i < n; ++i) {
    int b = __decode(&s[i], t.s + k, t.n - k);
    k += b > 0 ? b : 1;
  }
  free(t.s);
  if (r < 0 || i >= n) {
    if (n > 0)
      s[n - 1] = 0;
    return -1;
  }
  s[i] = 0;
  return r;
}
#define WITH_ARGS(call) \
  { va_list ap; va_start(ap, fmt); int r = call; va_end(ap); return r; }
int vwprintf(const wchar_t *restrict fmt, va_list ap) { return vfwprintf(stdout, fmt, ap); }
int wprintf(const wchar_t *restrict fmt, ...) WITH_ARGS(vfwprintf(stdout, fmt, ap))
int fwprintf(FILE *restrict fp, const wchar_t *restrict fmt, ...) WITH_ARGS(vfwprintf(fp, fmt, ap))
int swprintf(wchar_t *restrict s, size_t n, const wchar_t *restrict fmt, ...) WITH_ARGS(vswprintf(s, n, fmt, ap))

static int scan(FILE *fp, const wchar_t *fmt, va_list ap) {
  if (fwide(fp, 1) < 0)
    return -1;
  char *f = narrow(fmt);
  if (fp->unget_wide != 0 && fp->unget_wide <= 128) {
    ungetc(fp->unget_wide - 1, fp);
    fp->unget_wide = 0;
  }
  fp->flag &= ~FF_WIDE;
  int r = vfscanf(fp, f, ap);
  fp->flag |= FF_WIDE;
  free(f);
  return r;
}
int wscanf(const wchar_t *restrict fmt, ...) WITH_ARGS(scan(stdin, fmt, ap))
int fwscanf(FILE *restrict fp, const wchar_t *restrict fmt, ...) WITH_ARGS(scan(fp, fmt, ap))
int swscanf(const wchar_t *restrict s, const wchar_t *restrict fmt, ...) {
  char *b = narrow(s), *f = narrow(fmt);
  va_list ap;
  va_start(ap, fmt);
  int r = vsscanf(b, f, ap);
  va_end(ap);
  free(b);
  free(f);
  return r;
}
