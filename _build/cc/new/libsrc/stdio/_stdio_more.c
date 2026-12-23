#include "stdio.h"
#include "./_file.h"

void rewind(FILE *fp) { fseek(fp, 0, SEEK_SET); }
void clearerr(FILE *fp) { fp->flag &= ~FF_EOF; }
int ferror(FILE *fp) { (void)fp; return 0; }
int setvbuf(FILE *fp, char *buf, int mode, size_t size) { (void)fp; (void)buf; (void)mode; (void)size; return 0; }
void setbuf(FILE *fp, char *buf) { (void)fp; (void)buf; }
int vscanf(const char *fmt, va_list ap) { return vfscanf(stdin, fmt, ap); }
