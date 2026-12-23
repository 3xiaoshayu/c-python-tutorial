#pragma once

// The old names for what is in limits.h and float.h now.
#include <float.h>
#include <limits.h>

#define CHARBITS   (sizeof(char) * 8)
#define SHORTBITS  (sizeof(short) * 8)
#define INTBITS    (sizeof(int) * 8)
#define LONGBITS   (sizeof(long) * 8)
#define PTRBITS    (sizeof(char*) * 8)
#define DOUBLEBITS (sizeof(double) * 8)
#define FLOATBITS  (sizeof(float) * 8)
#define MINSHORT   SHRT_MIN
#define MININT     INT_MIN
#define MINLONG    LONG_MIN
#define MAXSHORT   SHRT_MAX
#define MAXINT     INT_MAX
#define MAXLONG    LONG_MAX
#define HIBITS     MINSHORT
#define HIBITL     MINLONG
#define MAXDOUBLE  DBL_MAX
#ifndef MAXFLOAT
#define MAXFLOAT   FLT_MAX
#endif
#define MINDOUBLE  DBL_MIN
#define MINFLOAT   FLT_MIN
#define BITSPERBYTE  CHAR_BIT
