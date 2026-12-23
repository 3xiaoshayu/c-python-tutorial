// The rest of <math.h>.  Exact where exactness can be had, otherwise good for about 14 digits.
#include "math.h"
#include "errno.h"
#include "stdint.h"

double logb(double x) {
  int e;
  if (x == 0)
    return -HUGE_VAL;
  if (!isfinite(x))
    return x * x;
  frexp(x, &e);
  return e - 1;
}
int ilogb(double x) {
  int e;
  if (x == 0 || !isfinite(x)) {
    errno = EDOM;
    return isinf(x) ? 2147483647 : FP_ILOGB0;
  }
  frexp(x, &e);
  return e - 1;
}
double scalbn(double x, int n) { return ldexp(x, n); }
double scalbln(double x, long n) { return ldexp(x, n > 10000 ? 10000 : n < -10000 ? -10000 : (int)n); }

double remquo(double x, double y, int *quo) {
  *quo = 0;
  if (isnan(x) || isnan(y))
    return x + y;
  if (isinf(x) || y == 0) {
    errno = EDOM;
    return -NAN;
  }
  if (isinf(y))
    return x;
  double a = fabs(x), b = fabs(y);
  int q = 0;
  if (b < 0x1p+1019)
    a = fmod(a, 8 * b);
  if (b < 0x1p+1020 && a >= 4 * b) { a -= 4 * b; q += 4; }
  if (b < 0x1p+1022 && a >= 2 * b) { a -= 2 * b; q += 2; }
  if (b < 0x1p-1020 ? a + a > b : a > 0.5 * b) {
    a -= b;
    ++q;
    if (b < 0x1p-1020 ? a + a >= b : a >= 0.5 * b) {
      a -= b;
      ++q;
    }
  }
  *quo = signbit(x) != signbit(y) ? -q : q;
  return a == 0 ? copysign(0, x) : signbit(x) ? -a : a;
}
double remainder(double x, double y) { int q; return remquo(x, y, &q); }

double nextafter(double x, double y) {
  union { double d; int64_t i; } u;
  if (isnan(x) || isnan(y))
    return x + y;
  if (x == y)
    return y;
  u.d = x;
  if (x == 0) {
    u.i = 1;
    return copysign(u.d, y);
  }
  u.i += (x < y) == (x > 0) ? 1 : -1;
  if (isinf(u.d))
    errno = ERANGE;
  return u.d;
}
double nexttoward(double x, long double y) { return nextafter(x, (double)y); }
float nextafterf(float x, float y) {
  union { float f; int32_t i; } u;
  if (isnan(x) || isnan(y))
    return x + y;
  if (x == y)
    return y;
  u.f = x;
  if (x == 0) {
    u.i = 1;
    return (float)copysign(u.f, y);
  }
  u.i += (x < y) == (x > 0) ? 1 : -1;
  return u.f;
}
double nan(const char *tag) { (void)tag; return NAN; }
float nanf(const char *tag) { (void)tag; return NAN; }

// erf: a sum without cancellation; erfc: a continued fraction.
static double inner(double x) {
  double t = x, s = x;
  for (int n = 1; t > s * 1e-18; ++n) {
    t *= 2 * x * x / (2 * n + 1);
    s += t;
  }
  return M_2_SQRTPI * exp(-x * x) * s;
}
static double tail(double x) {
  double f = 0;
  for (int k = x < 2 ? 500 : 100; k > 0; --k)
    f = 0.5 * k / (x + f);
  return exp(-x * x) / (x + f) * (0.5 * M_2_SQRTPI);
}
double erf(double x) {
  double a = fabs(x);
  return isnan(x) || x == 0 ? x : copysign(a < 1.5 ? inner(a) : a > 6 ? 1 : 1 - tail(a), x);
}
double erfc(double x) {
  if (isnan(x))
    return x;
  if (x > 27.3 && !isinf(x))
    errno = ERANGE;
  return x < 0 ? 1 + erf(-x) : x < 1 ? 1 - inner(x) : x > 27.3 ? 0 : tail(x);
}

// The formula of Lanczos, with the numbers of Godfrey.
static const double kLanczos[] = {
  0.99999999999999709182, 57.156235665862923517, -59.597960355475491248, 14.136097974741747174, -0.49191381609762019978,
  0.33994649984811888699e-4, 0.46523628927048575665e-4, -0.98374475304879564677e-4, 0.15808870322491248884e-3, -0.21026444172410488319e-3,
  0.21743961811521264320e-3, -0.16431810653676389022e-3, 0.84418223983852743293e-4, -0.26190838401581408670e-4, 0.36899182659531622704e-5,
};
static double lanczos(double x) {
  double s = 0;
  for (int i = 14; i > 0; --i)
    s += kLanczos[i] / (x - 1 + i);
  return (s + kLanczos[0]) * 2.5066282746310005024;
}
#define SHIFT  (607.0 / 128 - 0.5)
static double sin_pi(double x) {  // sin(pi * x)
  double r = fmod(fabs(x), 2);
  double s = r <= 0.25 ? sin(M_PI * r) : r <= 0.75 ? cos(M_PI * (0.5 - r)) : r <= 1.25 ? sin(M_PI * (1 - r)) : r <= 1.75 ? -cos(M_PI * (1.5 - r)) : sin(M_PI * (r - 2));
  return x < 0 ? -s : s;
}

int signgam;
double lgamma(double x) {
  signgam = 1;
  if (isnan(x))
    return x;
  if (isinf(x))
    return HUGE_VAL;
  if (x <= 0 && x == floor(x)) {
    errno = ERANGE;
    if (x == 0 && signbit(x))
      signgam = -1;
    return HUGE_VAL;
  }
  if (x == 1 || x == 2)
    return 0;
  if (fabs(x) < 1e-17) {
    signgam = x < 0 ? -1 : 1;
    return -log(fabs(x));
  }
  if (x < 0.5) {
    double s = sin_pi(x), r = log(M_PI / fabs(s)) - lgamma(1 - x);
    signgam = s < 0 ? -1 : 1;
    return r;
  }
  if (x > 1e17) {
    double r = x * (log(x) - 1);
    if (isinf(r))
      errno = ERANGE;
    return r;
  }
  double t = x + SHIFT;
  return (x - 0.5) * log(t) - t + log(lanczos(x));
}
double gamma(double x) { return lgamma(x); }

double tgamma(double x) {
  if (isnan(x) || (isinf(x) && x > 0))
    return x;
  if (x == 0) {
    errno = ERANGE;
    return copysign(HUGE_VAL, x);
  }
  if (x < 0 && x == floor(x)) {
    errno = EDOM;
    return NAN;
  }
  if (x > 171.62 || (x > 0 && x < 5.6e-309)) {
    errno = ERANGE;
    return HUGE_VAL;
  }
  if (x > 0 && x == floor(x)) {
    double r = 1;
    for (int i = 2; i < x; ++i)
      r *= i;
    return r;
  }
  if (x < 0.5)
    return x < -184 ? copysign(0, sin_pi(x)) : M_PI / (sin_pi(x) * tgamma(1 - x));
  double t = x + SHIFT, p = pow(t, (x - 0.5) / 2);
  return p * exp(-t) * p * lanczos(x);
}

// Bessel functions, from their integrals.
double jn(int n, double x) {
  if (isnan(x) || isinf(x))
    return isnan(x) ? x : 0;
  int steps = 64 + 2 * (n < 0 ? -n : n) + (int)(fabs(x) > 1e5 ? 2e5 : 2 * fabs(x));
  double s = 0.5 * (1 + (n % 2 != 0 ? -1 : 1));
  for (int i = 1; i < steps; ++i) {
    double t = M_PI * i / steps;
    s += cos(n * t - x * sin(t));
  }
  return s / steps;
}
double j0(double x) { return jn(0, x); }
double j1(double x) { return jn(1, x); }

static double wave(double t, double x, int n) { return sin(x * sin(t) - n * t); }
static double fall(double t, double x, int n) { return (exp(n * t) + (n % 2 != 0 ? -1 : 1) * exp(-n * t)) * exp(-x * sinh(t)); }
static double area(double (*f)(double t, double x, int n), double b, double x, int n) {  // Romberg
  double r[16];
  double h = b;
  r[0] = 0.5 * h * (f(0, x, n) + f(b, x, n));
  for (int k = 1; k < 15; ++k) {
    double s = 0, before = r[0], p = 1;
    h *= 0.5;
    for (int i = 1; i < 1 << k; i += 2)
      s += f(i * h, x, n);
    r[0] = 0.5 * before + h * s;
    for (int j = 1; j <= k; ++j) {
      double old = r[j];
      p *= 4;
      r[j] = r[j - 1] + (r[j - 1] - before) / (p - 1);
      before = old;
    }
    if (k > 6 && fabs(r[k] - r[k - 1]) < 1e-15 * fabs(r[k]))
      return r[k];
  }
  return r[14];
}
static double second(int n, double x) {
  if (isnan(x))
    return x;
  if (x <= 0) {
    errno = x == 0 ? ERANGE : EDOM;
    return x == 0 ? -HUGE_VAL : NAN;
  }
  return isinf(x) ? 0 : (area(wave, M_PI, x, n) - area(fall, asinh(750 / x), x, n)) / M_PI;
}
double y0(double x) { return second(0, x); }
double y1(double x) { return second(1, x); }
double yn(int n, double x) {
  int sign = 1;
  if (n < 0) {
    n = -n;
    sign = n % 2 != 0 ? -1 : 1;
  }
  double a = y0(x), b = n == 0 ? a : y1(x);
  for (int i = 1; i < n && isfinite(b); ++i) {
    double c = 2 * i / x * b - a;
    a = b;
    b = c;
  }
  return sign * b;
}
