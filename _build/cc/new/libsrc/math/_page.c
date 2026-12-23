// Mathematics comes from the page: Math.sin and friends.
#include "math.h"
#include "errno.h"
#include "stdbool.h"

// Numbers without a result: errno is set where glibc sets it, and the sign is the one that x86-64 shows as -nan.
static double none(int sign) {
  errno = EDOM;
  return copysign(NAN, sign);
}
static double range(double r, bool wrong) {
  if (wrong)
    errno = ERANGE;
  return r;
}

#define FROM_PAGE(name)  __attribute__((import_module("math"), import_name(name))) extern double

FROM_PAGE("@sin") js_sin(double x);
double sin(double x) {
  if (x != x)
    return x;
  if (isinf(x))
    return none(-1);
  return js_sin(x);
}
FROM_PAGE("@cos") js_cos(double x);
double cos(double x) {
  if (x != x)
    return x;
  if (isinf(x))
    return none(-1);
  return js_cos(x);
}
FROM_PAGE("@tan") js_tan(double x);
double tan(double x) {
  if (x != x)
    return x;
  if (isinf(x))
    return none(-1);
  return js_tan(x);
}
FROM_PAGE("@asin") js_asin(double x);
double asin(double x) {
  if (x != x)
    return x;
  if (fabs(x) > 1)
    return none(1);
  return js_asin(x);
}
FROM_PAGE("@acos") js_acos(double x);
double acos(double x) {
  if (x != x)
    return x;
  if (fabs(x) > 1)
    return none(1);
  return js_acos(x);
}
FROM_PAGE("@atan") js_atan(double x);
double atan(double x) {
  if (x != x)
    return x;
  return js_atan(x);
}
FROM_PAGE("@sinh") js_sinh(double x);
double sinh(double x) {
  if (x != x)
    return x;
  double r = js_sinh(x);
  return range(r, isinf(r) && !isinf(x));
}
FROM_PAGE("@cosh") js_cosh(double x);
double cosh(double x) {
  if (x != x)
    return x;
  double r = js_cosh(x);
  return range(r, isinf(r) && !isinf(x));
}
FROM_PAGE("@tanh") js_tanh(double x);
double tanh(double x) {
  if (x != x)
    return x;
  return js_tanh(x);
}
FROM_PAGE("@asinh") js_asinh(double x);
double asinh(double x) {
  if (x != x)
    return x;
  return js_asinh(x);
}
FROM_PAGE("@acosh") js_acosh(double x);
double acosh(double x) {
  if (x != x)
    return x;
  if (x < 1)
    return none(-1);
  return js_acosh(x);
}
FROM_PAGE("@atanh") js_atanh(double x);
double atanh(double x) {
  if (x != x)
    return x;
  if (fabs(x) > 1)
    return none(-1);
  if (fabs(x) == 1)
    return range(copysign(HUGE_VAL, x), true);
  return js_atanh(x);
}
FROM_PAGE("@exp") js_exp(double x);
double exp(double x) {
  if (x != x)
    return x;
  double r = js_exp(x);
  return range(r, (isinf(r) || r == 0) && isfinite(x));
}
FROM_PAGE("@exp2") js_exp2(double x);
double exp2(double x) {
  if (x != x)
    return x;
  double r = js_exp2(x);
  return range(r, (isinf(r) || r == 0) && isfinite(x));
}
FROM_PAGE("@expm1") js_expm1(double x);
double expm1(double x) {
  if (x != x)
    return x;
  double r = js_expm1(x);
  return range(r, isinf(r) && !isinf(x));
}
FROM_PAGE("@log") js_log(double x);
double log(double x) {
  if (x != x)
    return x;
  if (x < 0)
    return none(-1);
  if (x == 0)
    return range(-HUGE_VAL, true);
  return js_log(x);
}
FROM_PAGE("@log2") js_log2(double x);
double log2(double x) {
  if (x != x)
    return x;
  if (x < 0)
    return none(-1);
  if (x == 0)
    return range(-HUGE_VAL, true);
  return js_log2(x);
}
FROM_PAGE("@log10") js_log10(double x);
double log10(double x) {
  if (x != x)
    return x;
  if (x < 0)
    return none(1);
  if (x == 0)
    return range(-HUGE_VAL, true);
  return js_log10(x);
}
FROM_PAGE("@log1p") js_log1p(double x);
double log1p(double x) {
  if (x != x)
    return x;
  if (x < -1)
    return none(-1);
  if (x == -1)
    return range(-HUGE_VAL, true);
  return js_log1p(x);
}
FROM_PAGE("@cbrt") js_cbrt(double x);
double cbrt(double x) {
  if (x != x)
    return x;
  return js_cbrt(x);
}
FROM_PAGE("@pow") js_pow(double x, double y);
double pow(double x, double y) {
  if (y == 0 || x == 1)
    return 1;
  if (x != x || y != y)
    return x != x ? x : y;
  if (isinf(y) && x == -1)
    return 1;
  if (x < 0 && isfinite(x) && isfinite(y) && y != floor(y))
    return none(-1);
  double r = js_pow(x, y);
  return range(r, isfinite(x) && isfinite(y) && (isinf(r) || (r == 0 && x != 0)));
}
FROM_PAGE("@atan2") js_atan2(double y, double x);
double atan2(double y, double x) {
  if (x != x || y != y)
    return y != y ? y : x;
  double r = js_atan2(y, x);
  return range(r, r == 0 && y != 0 && isfinite(x));
}
FROM_PAGE("@fmod") js_fmod(double x, double y);
double fmod(double x, double y) {
  if (x != x || y != y)
    return x != x ? x : y;
  return isinf(x) || y == 0 ? none(-1) : js_fmod(x, y);
}
