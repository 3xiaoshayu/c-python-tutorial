#include "math.h"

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
double fmin(double x, double y) { return x != x || y < x ? y : x; }
double fmax(double x, double y) { return x != x || y > x ? y : x; }
double fdim(double x, double y) { return x > y ? x - y : 0; }
double exp2(double x) { return pow(2, x); }
double fma(double x, double y, double z) { return x * y + z; }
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
