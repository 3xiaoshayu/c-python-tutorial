#include "string.h"
#include "stdio.h"

char *strsep(char **s, const char *delim) {
  char *p = *s;
  if (p == NULL)
    return NULL;
  char *q = p + strcspn(p, delim);
  if (*q != '\0')
    *q++ = '\0';
  else
    q = NULL;
  *s = q;
  return p;
}
size_t strxfrm(char *dst, const char *src, size_t n) {
  size_t len = strlen(src);
  if (n > 0) {
    strncpy(dst, src, n - 1);
    dst[n - 1] = '\0';
  }
  return len;
}
void bzero(void *p, size_t n) { memset(p, 0, n); }
void bcopy(const void *src, void *dst, size_t n) { memmove(dst, src, n); }
int bcmp(const void *p, const void *q, size_t n) { return memcmp(p, q, n); }
char *index(const char *s, int c) { return strchr(s, c); }
char *rindex(const char *s, int c) { return strrchr(s, c); }
int ffs(int i) {
  int n = 1;
  if (i == 0)
    return 0;
  for (unsigned u = i; (u & 1) == 0; u >>= 1)
    ++n;
  return n;
}
