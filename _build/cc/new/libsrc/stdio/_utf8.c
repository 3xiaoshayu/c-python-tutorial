#include "./_format.h"

// Characters outside of ASCII are only known after setlocale(LC_ALL, ""), as on Linux.
int __utf8;

// Writes the bytes of a character, and says how many there are; -1: there is no such character.
int __encode(char *s, wchar_t w) {
  unsigned c = (unsigned)w;
  if (c < 0x80) {
    s[0] = c;
    return 1;
  }
  if (!__utf8 || c > 0x10ffff || (c >= 0xd800 && c < 0xe000))
    return -1;
  int n = c < 0x800 ? 2 : c < 0x10000 ? 3 : 4;
  for (int i = n; --i > 0; c >>= 6)
    s[i] = 0x80 | (c & 0x3f);
  s[0] = (0xf00 >> n) | c;
  return n;
}

// Reads a character of at most n bytes, and says how many were used; -1: nonsense, -2: more bytes are needed.
int __decode(wchar_t *w, const char *s, size_t n) {
  const unsigned char *p = (const unsigned char*)s;
  if (n == 0)
    return -2;
  unsigned c = p[0];
  if (c < 0x80) {
    *w = c;
    return 1;
  }
  int len = c >= 0xf0 ? 4 : c >= 0xe0 ? 3 : 2;
  if (!__utf8 || c < 0xc2 || c > 0xf4)
    return -1;
  c &= 0x7f >> len;
  for (int i = 1; i < len; ++i) {
    if ((size_t)i >= n)
      return -2;
    if ((p[i] & 0xc0) != 0x80)
      return -1;
    c = c << 6 | (p[i] & 0x3f);
  }
  if ((len == 3 && c < 0x800) || (len == 4 && c < 0x10000) || c > 0x10ffff || (c >= 0xd800 && c < 0xe000))
    return -1;
  *w = c;
  return len;
}
