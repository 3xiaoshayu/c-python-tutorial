#include "stdio.h"
#include "unistd.h"
#include "./_file.h"
#include "./_format.h"

void rewind(FILE *fp) { fseek(fp, 0, SEEK_SET); clearerr(fp); }
void clearerr(FILE *fp) { fp->flag &= ~(FF_EOF | FF_ERROR); }
int ferror(FILE *fp) { return (fp->flag & FF_ERROR) != 0; }
// freopen("in.txt", "r", stdin): in the page the keyboard stays the keyboard and the screen the screen.
FILE *freopen(const char *name, const char *mode, FILE *fp) {
  if (fp == stdin || fp == stdout || fp == stderr)
    return fp;
  fclose(fp);
  return fopen(name, mode);
}
int setvbuf(FILE *fp, char *buf, int mode, size_t size) { (void)fp; (void)buf; (void)mode; (void)size; return 0; }
void setbuf(FILE *fp, char *buf) { (void)fp; (void)buf; }
int vscanf(const char *fmt, va_list ap) { return vfscanf(stdin, fmt, ap); }

int getc(FILE *fp) { return fgetc(fp); }
int putc(int c, FILE *fp) { return fputc(c, fp); }
int getc_unlocked(FILE *fp) { return fgetc(fp); }
int putc_unlocked(int c, FILE *fp) { return fputc(c, fp); }
int getchar_unlocked(void) { return fgetc(stdin); }
int putchar_unlocked(int c) { return fputc(c, stdout); }
int fgetpos(FILE *restrict fp, fpos_t *restrict pos) { return (pos->pos = ftell(fp)) < 0 ? -1 : 0; }
int fsetpos(FILE *fp, const fpos_t *pos) { return fseek(fp, pos->pos, SEEK_SET); }
char *tmpnam(char *s) {
  static char own[L_tmpnam];
  static unsigned n;
  if (s == NULL)
    s = own;
  sprintf(s, "/tmp/file%06X", 0xA1B2C3u + 7919 * n++);
  return s;
}

static void put(void *to, const char *s, size_t n) { write(*(int*)to, s, n); }
int vdprintf(int fd, const char *fmt, va_list ap) { return _format(put, &fd, fmt, ap); }
int dprintf(int fd, const char *fmt, ...) {
  va_list ap;
  va_start(ap, fmt);
  int n = vdprintf(fd, fmt, ap);
  va_end(ap);
  return n;
}
