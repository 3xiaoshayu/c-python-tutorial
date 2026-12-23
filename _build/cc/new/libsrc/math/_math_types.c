// float and long double: worked out as a double.
#include "math.h"

float sinhf(float x) { return (float)sinh(x); }
float coshf(float x) { return (float)cosh(x); }
float tanhf(float x) { return (float)tanh(x); }
float asinhf(float x) { return (float)asinh(x); }
float acoshf(float x) { return (float)acosh(x); }
float atanhf(float x) { return (float)atanh(x); }
float exp2f(float x) { return (float)exp2(x); }
float expm1f(float x) { return (float)expm1(x); }
float log1pf(float x) { return (float)log1p(x); }
float logbf(float x) { return (float)logb(x); }
float rintf(float x) { return (float)rint(x); }
float nearbyintf(float x) { return (float)nearbyint(x); }
float erff(float x) { return (float)erf(x); }
float erfcf(float x) { return (float)erfc(x); }
float tgammaf(float x) { return (float)tgamma(x); }
float lgammaf(float x) { return (float)lgamma(x); }
int ilogbf(float x) { return ilogb(x); }
float scalbnf(float x, int n) { return (float)ldexp(x, n); }
float ldexpf(float x, int n) { return (float)ldexp(x, n); }
float frexpf(float x, int *p) { return (float)frexp(x, p); }
float modff(float x, float *whole) { double w, r = modf(x, &w); *whole = (float)w; return (float)r; }
long lroundf(float x) { return lround(x); }
long long llroundf(float x) { return llround(x); }
long lrintf(float x) { return lrint(x); }
long long llrintf(float x) { return llrint(x); }
float fdimf(float x, float y) { return (float)fdim(x, y); }
float fmaf(float x, float y, float z) { return (float)((double)x * y + z); }
float remainderf(float x, float y) { return (float)remainder(x, y); }
float copysignf(float x, float y) { return (float)copysign(x, y); }

long double sqrtl(long double x) { return sqrt((double)x); }
long double cbrtl(long double x) { return cbrt((double)x); }
long double sinl(long double x) { return sin((double)x); }
long double cosl(long double x) { return cos((double)x); }
long double tanl(long double x) { return tan((double)x); }
long double asinl(long double x) { return asin((double)x); }
long double acosl(long double x) { return acos((double)x); }
long double atanl(long double x) { return atan((double)x); }
long double sinhl(long double x) { return sinh((double)x); }
long double coshl(long double x) { return cosh((double)x); }
long double tanhl(long double x) { return tanh((double)x); }
long double asinhl(long double x) { return asinh((double)x); }
long double acoshl(long double x) { return acosh((double)x); }
long double atanhl(long double x) { return atanh((double)x); }
long double expl(long double x) { return exp((double)x); }
long double exp2l(long double x) { return exp2((double)x); }
long double expm1l(long double x) { return expm1((double)x); }
long double logl(long double x) { return log((double)x); }
long double log10l(long double x) { return log10((double)x); }
long double log2l(long double x) { return log2((double)x); }
long double log1pl(long double x) { return log1p((double)x); }
long double logbl(long double x) { return logb((double)x); }
long double floorl(long double x) { return floor((double)x); }
long double ceill(long double x) { return ceil((double)x); }
long double roundl(long double x) { return round((double)x); }
long double truncl(long double x) { return trunc((double)x); }
long double rintl(long double x) { return rint((double)x); }
long double nearbyintl(long double x) { return nearbyint((double)x); }
long double erfl(long double x) { return erf((double)x); }
long double erfcl(long double x) { return erfc((double)x); }
long double tgammal(long double x) { return tgamma((double)x); }
long double lgammal(long double x) { return lgamma((double)x); }
long double powl(long double x, long double y) { return pow((double)x, (double)y); }
long double fmodl(long double x, long double y) { return fmod((double)x, (double)y); }
long double atan2l(long double x, long double y) { return atan2((double)x, (double)y); }
long double hypotl(long double x, long double y) { return hypot((double)x, (double)y); }
long double fmaxl(long double x, long double y) { return fmax((double)x, (double)y); }
long double fminl(long double x, long double y) { return fmin((double)x, (double)y); }
long double fdiml(long double x, long double y) { return fdim((double)x, (double)y); }
long double remainderl(long double x, long double y) { return remainder((double)x, (double)y); }
long double copysignl(long double x, long double y) { return copysign((double)x, (double)y); }
long double nextafterl(long double x, long double y) { return nextafter((double)x, (double)y); }
long double ldexpl(long double x, int n) { return ldexp((double)x, n); }
long double frexpl(long double x, int *p) { return frexp((double)x, p); }
long double modfl(long double x, long double *whole) { double w, r = modf((double)x, &w); *whole = w; return r; }
long lroundl(long double x) { return lround((double)x); }
long long llroundl(long double x) { return llround((double)x); }
