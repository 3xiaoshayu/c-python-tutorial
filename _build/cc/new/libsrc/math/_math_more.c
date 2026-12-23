#include "math.h"
#include "errno.h"

double trunc(double x) { return x < 0 ? ceil(x) : floor(x); }
double round(double x) {
  double t = trunc(x);
  return fabs(x - t) >= 0.5 ? t + (x < 0 ? -1 : 1) : t;
}
double rint(double x) {  // halves go to the even neighbour
  (void)x;
  __asm volatile("32,0,158");  // local.get 0, f64.nearest
}
double nearbyint(double x) { return rint(x); }
long lround(double x) { return (long)round(x); }
long long llround(double x) { return (long long)round(x); }
long lrint(double x) { return (long)rint(x); }
long long llrint(double x) { return (long long)rint(x); }
double fmin(double x, double y) { return y != y || x < y ? x : y; }
double fmax(double x, double y) { return y != y || x > y ? x : y; }
double fdim(double x, double y) {
  double r = x != x || y != y ? x + y : x > y ? x - y : 0;
  if (isinf(r) && isfinite(x) && isfinite(y))
    errno = ERANGE;
  return r;
}
// The product in two parts, then the sum in two parts: rounded once.
static double split(double a, double b, double *rest) {
  double p = a * b, c = a * 134217729, d = b * 134217729, ah = c - (c - a), al = a - ah, bh = d - (d - b), bl = b - bh;
  *rest = ((ah * bh - p) + ah * bl + al * bh) + al * bl;
  return p;
}
double fma(double x, double y, double z) {
  double e, p = split(x, y, &e), s = p + z, t = s - p;
  if (!isfinite(s) || fabs(p) > 0x1p+900 || fabs(p) < 0x1p-900 || fabs(x) > 0x1p+900 || fabs(y) > 0x1p+900)
    return x * y + z;
  return s + (((p - (s - t)) + (z - t)) + e);
}
// The way glibc does it: a square root, and then what the rounding lost.
static double diagonal(double a, double b) {
  double h = sqrt(a * a + b * b), t1, t2;
  if (h <= 2 * b) {
    double delta = h - b;
    t1 = a * (2 * delta - a);
    t2 = (delta - 2 * (a - b)) * delta;
  } else {
    double delta = h - a;
    t1 = 2 * delta * (a - 2 * b);
    t2 = (4 * delta - b) * b + delta * delta;
  }
  return h - (t1 + t2) / (2 * h);
}
double hypot(double x, double y) {
  double a = fmax(fabs(x), fabs(y)), b = fmin(fabs(x), fabs(y));
  if (!isfinite(x) || !isfinite(y))
    return isinf(x) || isinf(y) ? HUGE_VAL : x + y;
  if (a > 0x1p+1023 || (a > 0x1p+511 && isinf(diagonal(a * 0x1p-600, b * 0x1p-600) / 0x1p-600)))
    errno = isinf(diagonal(a * 0x1p-600, b * 0x1p-600) / 0x1p-600) ? ERANGE : errno;
  if (b <= a * 0x1p-54)
    return a + b;
  if (a > 0x1p+511)
    return diagonal(a * 0x1p-600, b * 0x1p-600) / 0x1p-600;
  if (b < 0x1p-459)
    return diagonal(a / 0x1p-600, b / 0x1p-600) * 0x1p-600;
  return diagonal(a, b);
}
float powf(float x, float y) { return (float)pow(x, y); }
float fmodf(float x, float y) { return (float)fmod(x, y); }
float atan2f(float x, float y) { return (float)atan2(x, y); }
float hypotf(float x, float y) { return (float)hypot(x, y); }
float fminf(float x, float y) { return (float)fmin(x, y); }
float fmaxf(float x, float y) { return (float)fmax(x, y); }
float sqrtf(float x) { return (float)sqrt(x); }
float floorf(float x) { return (float)floor(x); }
float ceilf(float x) { return (float)ceil(x); }
float roundf(float x) { return (float)round(x); }
float truncf(float x) { return (float)trunc(x); }
float sinf(float x) { return (float)sin(x); }
float cosf(float x) { return (float)cos(x); }
float tanf(float x) { return (float)tan(x); }
float asinf(float x) { return (float)asin(x); }
float acosf(float x) { return (float)acos(x); }
float atanf(float x) { return (float)atan(x); }
float expf(float x) { return (float)exp(x); }
float logf(float x) { return (float)log(x); }
float log10f(float x) { return (float)log10(x); }
float log2f(float x) { return (float)log2(x); }
float cbrtf(float x) { return (float)cbrt(x); }
