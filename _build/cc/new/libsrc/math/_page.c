// Mathematics comes from the page: Math.sin and friends.
#include "math.h"

#define FROM_PAGE(name)  __attribute__((import_module("math"), import_name(name))) extern double

FROM_PAGE("@sin") js_sin(double x);
double sin(double x) { return js_sin(x); }
FROM_PAGE("@cos") js_cos(double x);
double cos(double x) { return js_cos(x); }
FROM_PAGE("@tan") js_tan(double x);
double tan(double x) { return js_tan(x); }
FROM_PAGE("@asin") js_asin(double x);
double asin(double x) { return js_asin(x); }
FROM_PAGE("@acos") js_acos(double x);
double acos(double x) { return js_acos(x); }
FROM_PAGE("@atan") js_atan(double x);
double atan(double x) { return js_atan(x); }
FROM_PAGE("@sinh") js_sinh(double x);
double sinh(double x) { return js_sinh(x); }
FROM_PAGE("@cosh") js_cosh(double x);
double cosh(double x) { return js_cosh(x); }
FROM_PAGE("@tanh") js_tanh(double x);
double tanh(double x) { return js_tanh(x); }
FROM_PAGE("@asinh") js_asinh(double x);
double asinh(double x) { return js_asinh(x); }
FROM_PAGE("@acosh") js_acosh(double x);
double acosh(double x) { return js_acosh(x); }
FROM_PAGE("@atanh") js_atanh(double x);
double atanh(double x) { return js_atanh(x); }
FROM_PAGE("@exp") js_exp(double x);
double exp(double x) { return js_exp(x); }
FROM_PAGE("@log") js_log(double x);
double log(double x) { return js_log(x); }
FROM_PAGE("@log10") js_log10(double x);
double log10(double x) { return js_log10(x); }
FROM_PAGE("@log2") js_log2(double x);
double log2(double x) { return js_log2(x); }
FROM_PAGE("@cbrt") js_cbrt(double x);
double cbrt(double x) { return js_cbrt(x); }
FROM_PAGE("@expm1") js_expm1(double x);
double expm1(double x) { return js_expm1(x); }
FROM_PAGE("@log1p") js_log1p(double x);
double log1p(double x) { return js_log1p(x); }
FROM_PAGE("@pow") js_pow(double x, double y);
double pow(double x, double y) { return js_pow(x, y); }
FROM_PAGE("@atan2") js_atan2(double x, double y);
double atan2(double x, double y) { return js_atan2(x, y); }
FROM_PAGE("@hypot") js_hypot(double x, double y);
double hypot(double x, double y) { return js_hypot(x, y); }
FROM_PAGE("@fmod") js_fmod(double x, double y);
double fmod(double x, double y) { return js_fmod(x, y); }
