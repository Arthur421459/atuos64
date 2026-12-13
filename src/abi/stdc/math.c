#include <math.h>
#include <errno.h>
#define SIGNAL_MASK    0x8000000000000000ULL
#define EXPONENT_MASK  0x7FF0000000000000ULL
#define MANTISSA_MASK  0x000FFFFFFFFFFFFFULL

#define SIGNAL_MASKF   0x80000000U
#define EXPONENT_MASKF 0x7F800000U
#define MANTISSA_MASKF 0x007FFFFFU

#include <string.h>
#include <stdint.h>
#include <stdbool.h>

int get_fp_type(double x) {
    uint64_t bits;

    memcpy(&bits, &x, sizeof(bits));
    int exponent = (bits >> 52) & 0x7FF;
    uint64_t mantissa = bits & MANTISSA_MASK;
    //uint64_t sign = bits & SIGNAL_MASK;

    if (exponent == 2047) {
        if (bits & MANTISSA_MASK) {
            return FP_NAN;
        }
        return FP_INFINITE;
    }

    if (exponent == 0) {
        if (mantissa == 0) {
            return FP_ZERO;
        }
        return FP_SUBNORMAL;
    }
    return FP_NORMAL;
}


double fabs(double x) {
    uint64_t bits;
    memcpy(&bits, &x, sizeof(bits));
    bits &= ~SIGNAL_MASK;
    memcpy(&x, &bits, sizeof(bits));
    return x;
}
double trunc(double x) {
    uint64_t bits;

    memcpy(&bits, &x, sizeof(bits));
    int exponent = (int)((bits >> 52) & 0x7FF) - 1023;

    if (exponent >= 52) return x;

    if (exponent < 0) {
        bits &= SIGNAL_MASK;
    } else {
        uint64_t fracmask = (1ULL << (52-exponent)) - 1;
        bits &= ~fracmask;
    }
    memcpy(&x, &bits, sizeof(bits));
    return x;
}

double copysign(double x, double y) {
    return signbit(y) ? -fabs(x) : fabs(x);
}

double floor(double x) {
    int ix = get_fp_type(x);
    if (ix == FP_INFINITE || ix == FP_ZERO || ix == FP_NAN) return x;
    uint64_t truncx = (double)(int64_t)x;

    return x > truncx ? truncx : truncx - 1;
}
double ceil(double x) {
    return -floor(-x);
}
double round(double x) {
    return trunc(x+copysign(0.5, x));
}

double fmod(double x, double y) {
    int ix = get_fp_type(x);
    int iy = get_fp_type(y);
    bool x_special = ix != FP_NORMAL && ix != FP_SUBNORMAL;
    bool y_special = iy != FP_NORMAL && iy != FP_SUBNORMAL;

    if (x_special || y_special) {
        if (ix == FP_ZERO && iy != FP_ZERO && iy != FP_NAN) return x;
        if (ix == FP_INFINITE && iy != FP_NAN) {
            errno = EDOM; return FP_NAN;
        }
        if (ix != FP_NAN && iy == FP_ZERO) {errno = EDOM; return FP_NAN;}
        if (ix != FP_INFINITE && iy == FP_INFINITE) return x;
        return NAN;
    }
    double n = trunc(x/y); // TODO: fix giant numbers
    return x - n * y;
}

double remainder(double x, double y) {
    int ix = get_fp_type(x);
    int iy = get_fp_type(y);

    bool x_special = ix != FP_NORMAL && ix != FP_SUBNORMAL;
    bool y_special = iy != FP_NORMAL && iy != FP_SUBNORMAL;
    if (x_special || y_special) {
        if (ix == FP_INFINITE && iy != FP_NAN) errno = EDOM;
        else if (iy == FP_ZERO && ix != FP_NAN) errno = EDOM;
        return NAN;
    }

    double n = x/y;
    double truncn = trunc(n);
    double decimaln = fabs(n - truncn);

    if (decimaln == 0.5) {
        n = (fmod(truncn, 2) == 0) ? truncn : truncn+copysign(1, n);
    } else {
        n = round(n);
    }
    double res = x - n * y;
    if (res == 0.0) {
        return copysign(0.0, x);
    }
    return res;
}
double remquo(double x, double y, int *quo) {
    int ix = get_fp_type(x);
    int iy = get_fp_type(y);

    bool x_special = ix != FP_NORMAL && ix != FP_SUBNORMAL;
    bool y_special = iy != FP_NORMAL && iy != FP_SUBNORMAL;
    if (x_special || y_special) {
        if (ix == FP_INFINITE && iy != FP_NAN) errno = EDOM;
        else if (iy == FP_ZERO && ix != FP_NAN) errno = EDOM;
        return NAN;
    }
    double n = x/y;
    double truncn = trunc(n);
    double decimaln = fabs(n - truncn);

    if (decimaln == 0.5) {
        n = (fmod(truncn, 2) == 0) ? truncn : truncn+copysign(1, n);
    } else {
        n = round(n);
    }
    *quo = ((int)n);
    return x - n * y;
}

double fmax(double x, double y) {
    if (x > y) {
        return x;
    } else if (y > x) {
        return y;
    } else {
        int ix = get_fp_type(x);
        int iy = get_fp_type(y);
        if (ix == FP_ZERO && iy == FP_ZERO) return +0.0;
        if (ix != FP_NAN) return x;
        return y;
    }
}

double fmin(double x, double y) {
    if (x < y) {
        return x;
    } else if (y < x) {
        return y;
    } else {
        int ix = get_fp_type(x);
        int iy = get_fp_type(y);
        if (ix == FP_ZERO && iy == FP_ZERO) {
            if (signbit(x) || signbit(y)) return -0.0;
            return +0.0;
        }
        if (ix != FP_NAN) return x;
        return y;
    }
}

double fdim(double x, double y) {
    int ix = get_fp_type(x);
    int iy = get_fp_type(y);

    if (ix == FP_NAN || iy == FP_NAN) return NAN;

    return fmax(x-y, 0);
}

double nan() {return NAN;}

double exp(double x) {
    int ix = get_fp_type(x);
    if (ix != FP_NORMAL && ix != FP_SUBNORMAL) {
        if (ix == FP_ZERO) return 1; // e^0 = 1
        if (ix == FP_INFINITE) {
            if (signbit(x)) return +0.0;
            return INFINITY;
        }
        if (ix == FP_NAN) return x;
    }

    if (x < 0)
        return 1.0 / exp(-x);

    long double result = 1;
    long double term = 1;
    long double previous = 0;

    int i = 1;
    while (result != previous) { // Σ[i=0..18] (x^i)/i! skiping first because (x^0)/0! = 1
        previous = result;
        term = term * x / i;
        result += term;
        i++;
    }
    return (double)result;
}
long double precise_exp(double x) {
    int ix = get_fp_type(x);
    if (ix != FP_NORMAL && ix != FP_SUBNORMAL) {
        if (ix == FP_ZERO) return 1; // e^0 = 1
        if (ix == FP_INFINITE) {
            if (signbit(x)) return +0.0;
            return INFINITY;
        }
        if (ix == FP_NAN) return x;
    }

    if (x < 0)
        return 1.0 / exp(-x);

    long double result = 1;
    long double term = 1;
    long double previous = 0;

    int i = 1;
    while (result != previous) { // Σ[i=0..18] (x^i)/i! skiping first because (x^0)/0! = 1
        previous = result;
        term = term * x / i;
        result += term;
        i++;
    }
    return result;
}

double expm1(double x) {
    int ix = get_fp_type(x);
    if (ix != FP_NORMAL && ix != FP_SUBNORMAL) {
        if (signbit(x) && ix == FP_INFINITE) return -1;
        if (ix == FP_ZERO || ix == FP_INFINITE || ix == FP_NAN) return x;
    }
    return exp(x)-1;
}
double exp2(double x) {
    int ix = get_fp_type(x);
    if (ix != FP_NORMAL && ix != FP_SUBNORMAL) {
        if (ix == FP_ZERO) return 1; // 2^0 = 1
        if (ix == FP_INFINITE) {
            if (signbit(x)) return +0.0;
            return INFINITY;
        }
        if (ix == FP_NAN) return x;
    }
    if (x >= 1024.0) return INFINITY;
    if (x <= -1075.0) return 0.0; 

    uint64_t resultbits = 0;
    int64_t truncx = (int64_t)x;
    double diff = x - (double)truncx;

    if (truncx >= -1022) {
        resultbits |= (uint64_t)(truncx + 1023) << 52;
    } else {
        resultbits |= 1ULL << (truncx + 1074);
    }
    double result = 0;
    memcpy(&result, &resultbits, sizeof(result));
    if (diff != 0.0) {
        result *= precise_exp(diff*LN_2);
    }
    return result;
}

long double logmantissa(long double x) {
    long double z = (x-1)/(x+1);
    long double zsquare = z*z;

    long double result = 0;
    long double previous = 1;

    long double term = z;

    int i = 1;
    while (previous != result) {
        previous = result;
        result += term / i;
        term *= zsquare; // z^1 * z^2 = z^3; z^3*z^2 = z^5;...
        i += 2;
    }
    result *= 2;

    return result;
}
double log(double x) {
    int ix = get_fp_type(x);
    if (ix == FP_ZERO) {
        errno = ERANGE;
        return -INFINITY;
    } 
    if (ix == FP_NAN) return x;
    if (signbit(x))  {
        errno = EDOM;
        return NAN;
    }

    if (x == 1.0) return 0.0;
    if (ix == FP_INFINITE) return x;

    int exponent = 0;

    if (ix == FP_SUBNORMAL) {
        x *= 0x1p52;
        exponent = -52;
    }
    if (x > SQRT2) {
        x *= 0.5;
        exponent++;
    }
    uint64_t bits;
    memcpy(&bits, &x, sizeof(bits));

    exponent += (int)((bits >> 52) & 0x7FF) - 1023;
    bits &= (MANTISSA_MASK | SIGNAL_MASK);
    bits |= 0x3ff0000000000000;

    memcpy(&x, &bits, sizeof(bits)); // now x has only the mantissa
    long double logm = logmantissa(x);

    long double exponentd = (long double)exponent;

    return (double)(logm + exponentd * LN2_HI + exponentd * LN2_LO);
}
double log10(double x) {
    return log(x)/LN_10;
}
double log1p(double x) {
    int ix = get_fp_type(x);
    if (ix == FP_ZERO) return x;
    return log(1+x);
}
double pow(double x, double y) {
    int ix = get_fp_type(x);
    int iy = get_fp_type(y);
    if (x == 1.0) return 1.0; // 1^y = 1
    if (iy == FP_ZERO) return 1.0; // x^0 = 1
    if ((ix != FP_NORMAL && ix != FP_SUBNORMAL) || (iy != FP_NORMAL && iy != FP_SUBNORMAL)) {
        if (x == -1.0 && iy == FP_INFINITE) return 1.0;
        if (fabs(x) < 1 && iy == FP_INFINITE) return signbit(y) ? INFINITY : 0.0;
        if (fabs(x) > 1 && iy == FP_INFINITE) return signbit(y) ? 0.0 : INFINITY;

        if (ix == FP_INFINITE) {
            if (iy == FP_NAN) return NAN;
            if (signbit(x)) {
                if (iy != FP_INFINITE && trunc(y) == y && fmod(y, 2.0) != 0.0) return signbit(y) ? -0.0 : -INFINITY;
                return signbit(y) ? 0.0 : INFINITY;
            }
            return signbit(y) ? 0.0 : INFINITY;
        }
        if (ix == FP_ZERO) {
            if (iy == FP_NAN) return NAN;
            if (iy == FP_INFINITE) {
                return signbit(x) ? INFINITY : 0.0;
            }
            if (trunc(y) == y && fmod(y, 2.0) != 0.0) {
                errno = ERANGE;
                return copysign((signbit(y)) ? INFINITY : 0.0, x);
            } 
            if (iy != FP_INFINITE) {
                double a = (signbit(y)) ? INFINITY : 0.0;
                if (signbit(y)) errno = ERANGE;
                return a;
            }

        }
        return NAN;
    }
    if (signbit(x) && (trunc(y) != y)) {
        errno = EDOM;
        return NAN;
    } 
    double result = 1;
    double diff;
    if (y >= -0x1p63 && y < 0x1p63) {
        int sbity = signbit(y);
        uint64_t inty = (sbity) ? (uint64_t)-y : (uint64_t)y;
        double helper = x;
        for (int i = 0; i < 64;i++) {
            uint64_t iinty = inty >> i;
            if (iinty == 0) break;
            if (iinty & 1) result *= helper;
            helper *= helper;
        }
        result = (sbity) ? 1.0 / result : result;
        diff = y - trunc(y);
    } else {
        diff = y;
    }
    if (diff != 0.0) {
        result *= precise_exp(diff*log(fabs(x)));
    }
    return (trunc(y) == y && fmod(y, 2.0) == 0.0) ? result : copysign(result, x);
}

double sqrt(double x) {
    if (x < 0.0) {errno = EDOM; return NAN;}
    int ix = get_fp_type(x);
    if (ix == FP_ZERO || ix == FP_NAN || ix == FP_INFINITE) return x;

    long double result = x >= 1.0 ? x : 1.0;
    long double previous = 0;
    long double lx = (long double)x;
    while (result != previous) {
        previous = result;
        result = (result + (lx/result))/2.0;
    }
    return result;
}
// float fabsf(float x) {
//     uint32_t bits;
//     memcpy(&bits, &x, sizeof(bits));
//     bits &= ~SIGNAL_MASKF;
//     memcpy(&x, &bits, sizeof(bits));
//     return x;
// }
