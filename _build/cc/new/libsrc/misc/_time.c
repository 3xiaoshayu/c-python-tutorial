#include "time.h"
#include "stdio.h"
#include "string.h"

// The page knows the calendar and the time zone.
__attribute__((import_module("js"), import_name("@calendar"))) extern void js_calendar(double t, int utc, int *tm);
__attribute__((import_module("js"), import_name("@seconds"))) extern double js_seconds(const int *tm);
__attribute__((import_module("js"), import_name("@ran"))) extern double js_ran(void);

static struct tm now;
clock_t clock(void) { return (clock_t)js_ran(); }
double difftime(time_t a, time_t b) { return (double)a - (double)b; }
struct tm *localtime(const time_t *t) { js_calendar(*t, 0, (int*)&now); return &now; }
struct tm *gmtime(const time_t *t) { js_calendar(*t, 1, (int*)&now); return &now; }
time_t mktime(struct tm *tm) { time_t t = (time_t)js_seconds((int*)tm); js_calendar(t, 0, (int*)tm); return t; }

static const char *const DAY[] = {"Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday"};
static const char *const MONTH[] = {"January", "February", "March", "April", "May", "June", "July", "August", "September", "October", "November", "December"};

char *asctime(const struct tm *t) {
  static char s[64];
  sprintf(s, "%.3s %.3s%3d %.2d:%.2d:%.2d %d\n", DAY[t->tm_wday], MONTH[t->tm_mon], t->tm_mday, t->tm_hour, t->tm_min, t->tm_sec, 1900 + t->tm_year);
  return s;
}
char *ctime(const time_t *t) { return asctime(localtime(t)); }

size_t strftime(char *s, size_t max, const char *f, const struct tm *t) {
  size_t n = 0;
  char b[80];
  for (; *f != '\0'; ++f) {
    const char *p = b;
    b[0] = *f; b[1] = '\0';
    if (*f == '%') {
      int h = t->tm_hour % 12 == 0 ? 12 : t->tm_hour % 12;
      switch (*++f) {
      case 'Y': sprintf(b, "%d", 1900 + t->tm_year); break;
      case 'y': sprintf(b, "%02d", t->tm_year % 100); break;
      case 'm': sprintf(b, "%02d", t->tm_mon + 1); break;
      case 'd': sprintf(b, "%02d", t->tm_mday); break;
      case 'e': sprintf(b, "%2d", t->tm_mday); break;
      case 'H': sprintf(b, "%02d", t->tm_hour); break;
      case 'I': sprintf(b, "%02d", h); break;
      case 'M': sprintf(b, "%02d", t->tm_min); break;
      case 'S': sprintf(b, "%02d", t->tm_sec); break;
      case 'j': sprintf(b, "%03d", t->tm_yday + 1); break;
      case 'u': sprintf(b, "%d", t->tm_wday == 0 ? 7 : t->tm_wday); break;
      case 'w': sprintf(b, "%d", t->tm_wday); break;
      case 'p': p = t->tm_hour < 12 ? "AM" : "PM"; break;
      case 'A': p = DAY[t->tm_wday]; break;
      case 'a': sprintf(b, "%.3s", DAY[t->tm_wday]); break;
      case 'B': p = MONTH[t->tm_mon]; break;
      case 'b': case 'h': sprintf(b, "%.3s", MONTH[t->tm_mon]); break;
      case 'F': sprintf(b, "%d-%02d-%02d", 1900 + t->tm_year, t->tm_mon + 1, t->tm_mday); break;
      case 'D': case 'x': sprintf(b, "%02d/%02d/%02d", t->tm_mon + 1, t->tm_mday, t->tm_year % 100); break;
      case 'T': case 'X': sprintf(b, "%02d:%02d:%02d", t->tm_hour, t->tm_min, t->tm_sec); break;
      case 'R': sprintf(b, "%02d:%02d", t->tm_hour, t->tm_min); break;
      case 'c': sprintf(b, "%.3s %.3s %2d %02d:%02d:%02d %d", DAY[t->tm_wday], MONTH[t->tm_mon], t->tm_mday, t->tm_hour, t->tm_min, t->tm_sec, 1900 + t->tm_year); break;
      case 'n': p = "\n"; break;
      case 't': p = "\t"; break;
      case '%': p = "%"; break;
      case '\0': --f; p = ""; break;
      default: sprintf(b, "%%%c", *f); break;
      }
    }
    size_t k = strlen(p);
    if (n + k >= max)
      return 0;
    memcpy(s + n, p, k);
    n += k;
  }
  if (max > 0)
    s[n] = '\0';
  return n;
}

int isblank(int c) { return c == ' ' || c == '\t'; }
