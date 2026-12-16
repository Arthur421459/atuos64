#ifndef _MATH_H
#define _MATH_H

// Remember: MATH IS USEFULLLLLLLLLL!!!!!!!!!!!!!!!!!!!!11!111


// Start of pi area
#define PI_2 1.57079632679489661923 // 0.5π = π/2
#define PI 3.14159265358979323846 // absolute π
#define PI_3_2 4.7123889803846898576939 // 1.5π = 3π/2
#define PI_2X 6.2831853071795864769252 // 2π

#define M_PI 3.14159265358979323846  // POSIX π
#define M_PI_2 1.57079632679489661923 // 0.5π = π/2
// End of pi area

#define LN_2 0.6931471805599453
#define LN_10 2.3025850929940456840179914546843642

#define SQRT2 1.4142135623730950488

#define LN2_HI 0.6931471803691238
#define LN2_LO 1.9082149292705877e-10

// from standard c
#define INFINITY ((union { unsigned int u; float f; }){ 0x7F800000U }.f)
#define NAN      ((union { unsigned int u; float f; }){ 0x7fc00000U }.f)


#define FP_NORMAL 2
#define FP_SUBNORMAL 4
#define FP_ZERO 8
#define FP_INFINITE 16
#define FP_NAN 32

#include <stdint.h>
#include <string.h>

#define signbit(x) ({ \
    __typeof__(x) _x = (x); \
    uint64_t bits = 0; \
    memcpy(&bits, &_x, sizeof(_x)); \
    (int)(bits >> (sizeof(_x) * 8 - 1)); \
})
#define isnan(x) ({ (x) != (x); })

// my constants


// from standard c //
double fma(double x, double y, double z);

double fabs(double x);
double trunc(double x);

double fmod(double x, double y);
double remainder(double x, double y);
double remquo(double x, double y, int *quo);

// max min functions
double fmax(double x, double y);
double fmin(double x, double y);

double floor(double x);
double ceil(double x);
double round(double x);

double fdim(double x, double y);
double nan();

// now the real math
double exp(double x);
double expm1(double x);
double exp2(double x);

double log(double x);
double log10(double x);
double log2(double x);
double log1p(double x);

double pow(double x, double y);
double sqrt(double x);
double cbrt(double x);
double hypot(double x, double y);

double sin(double x);
double cos(double x);
double tan(double x);

double asin(double x);
double acos(double x);
double atan(double x);
double atan2(double y, double x);

double sinh(double x);
double cosh(double x);
double tanh(double x);

double asinh(double x);
double acosh(double x);
double atanh(double x);
// my functions :)
int get_fp_type(double x);
#endif