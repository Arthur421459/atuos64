#include <math.h>
#include <errno.h>
#include <stddef.h>
#include <stdlib.h>
#define SIGNAL_MASK    0x8000000000000000ULL
#define EXPONENT_MASK  0x7FF0000000000000ULL
#define MANTISSA_MASK  0x000FFFFFFFFFFFFFULL

#define SIGNAL_MASKF   0x80000000U
#define EXPONENT_MASKF 0x7F800000U
#define MANTISSA_MASKF 0x007FFFFFU

#include <string.h>
#include <stdint.h>
#include <stdbool.h>
//#define FMA_HARDWARE
uint64_t decompd(double x, int *exponent, uint8_t *signal) {
    int ix = get_fp_type(x);
    uint8_t dec = 0;
    if (ix == FP_SUBNORMAL) {
        x *= 0x1p52;
        dec = 52;
    }
    uint64_t bits;
    memcpy(&bits, &x, sizeof(bits));
    *exponent = (int)((bits >> 52) & 0x7FF) - dec - 1023;
    *signal = (uint8_t)(bits >> 63);

    return bits & MANTISSA_MASK;
}
uint64_t grsl_round(uint64_t mantenied, uint64_t discard) {
    // implement G && (R || S || L) if true, increment mantenied
    if (discard >> 63 & 1) { // Check G
        if (discard & ((1ULL << 63) - 1)) { // Check R || S
            return mantenied+1;
        } else {
            return (mantenied & 1) ? mantenied+1 : mantenied; // else, check L
        }
    } else {
        return mantenied;
    }
}
double fma(double x, double y, double z) {
    int ix = get_fp_type(x);
    int iy = get_fp_type(y);
    int iz = get_fp_type(z);
    if ((ix == FP_ZERO && iy == FP_INFINITE) || (ix == FP_INFINITE && iy == FP_ZERO)) {
        if (iz != FP_NAN) errno = EDOM;
        return NAN;
    }
    if (ix == FP_NAN || iy == FP_NAN || iz == FP_NAN) return NAN;
    if (iz == FP_INFINITE) {
        double xy = x*y;
        int ixy = get_fp_type(xy);
        if (ixy == FP_INFINITE && signbit(xy) != signbit(z)) {errno = EDOM; return NAN;}
    }
    if (ix == FP_ZERO || iy == FP_ZERO) return z;

    double result = 0;
    #ifdef FMA_HARDWARE
    asm volatile ("vfmadd213sd" : "=x"(result) : "x"(x), "x"(y), "x"(z));
    #else
    uint64_t bits = 0;

    __uint128_t mantissa;
    int exponent = 0;
    uint8_t signal = 0;
    int exponentx;
    int exponenty;
    int exponentz;
    uint64_t mantissax;
    uint64_t mantissay;
    uint64_t mantissaz;
    uint8_t signalx = 0;
    uint8_t signaly = 0;
    uint8_t signalz = 0;

    // multiplicating...

    mantissax = decompd(x, &exponentx, &signalx);
    mantissay = decompd(y, &exponenty, &signaly);
    mantissaz = decompd(z, &exponentz, &signalz);

    mantissax |= (MANTISSA_MASK+1);
    mantissay |= (MANTISSA_MASK+1);
    mantissaz |= (MANTISSA_MASK+1);
    exponent = exponenty + exponentx;

    mantissa = (__uint128_t)mantissay * mantissax;
    signal = signaly ^ signalx;
    uint8_t rs = mantissa & 1;
    if (mantissa >> 105 & 1) {
        mantissa >>= 1;
        exponent++;
    }
    
    // if (!needround) {
    //     uint64_t discardedbits;
    //     discardedbits = mantissa & MANTISSA_MASK;
    //     mantissa >>= 53;
    //     if ((discardedbits >> 52) & 1 && ((discardedbits >> 51) & 1 ||
    //     (discardedbits & ((1ULL << 51) - 1)) != 0 ||
    //     mantissa & 1)) mantissa++;
    // } else {
    //     mantissa >>= 53;
    //     mantissa++;
    // }

    // now, adding
    if (z != 0.0) {
        __uint128_t extended = (__uint128_t)mantissaz << 52;
        if (exponentz > exponent) {
            int diff = exponentz - exponent;
            if (diff > 53) {
                rs |= mantissa != 0;
                mantissa = 0;
            } else if (diff > 0) {
                __uint128_t mask = (((__uint128_t)1 << diff) - 1);
                rs |= (mantissa & mask) != 0;
                mantissa >>= diff;
            }
            exponent = exponentz;
        } else if (exponentz < exponent) {
            int diff = exponent - exponentz;
            if (diff > 53) {
                rs |= extended != 0;
                extended = 0;
            } else if (diff > 0) {
                __uint128_t mask = (((__uint128_t)1 << diff) - 1);
                rs |= (extended & mask) != 0;
                extended >>= diff;
            }
        }
        if (signalz != signal) {
            if (extended > mantissa) {
                signal = signalz;
                mantissa = extended - mantissa;
            } else {
                mantissa -= extended;
            }
            while (!(mantissa >> 104)) {
                mantissa <<= 1;
                exponent--;
            }
        } else {
            mantissa += extended;
            while (mantissa >> 105) {
                rs |= mantissa & 1;
                mantissa >>= 1;
                exponent++;
            }
        }
    }
    uint64_t discarded = mantissa & ((1ULL << 53) - 1);
    discarded |= rs;

    bits |= grsl_round(mantissa >> 52 & MANTISSA_MASK, discarded); // add mantissa
    bits |= (exponent + 1023ULL) << 52;
    bits |= (uint64_t)signal << 63;

    memcpy(&result, &bits, sizeof(bits));
    #endif
    return result;
}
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
double log2(double x) {
    return (log(x)/LN2_HI)/LN2_LO;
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

    // uint64_t bits;
    // memcpy(&bits, &x, sizeof(bits));
    // int exponent = (int)((bits >> 52) & 0x7FF) - 1023;
    // exponent >>= 1; // equivalent to trunc(sqrt(x))

    // long double result = 0;
    // long double previous = 0;
    // long double lx = (long double)x;
    // while (result != previous) {
    //     previous = result;
    //     result = (result + (lx/result))/2.0;
    // }
    double result;
    asm volatile ("sqrtsd %1, %0" : "=x"(result) : "x"(x));

    return result;
}

double cbrt(double x) {
    int ix = get_fp_type(x);
    if (ix == FP_ZERO || ix == FP_NAN || ix == FP_INFINITE) return x;

    long double result = x >= 1.0 ? x : 1.0;
    long double previous = 0;
    long double lx = (long double)x;
    while (result != previous) {
        previous = result;
        result = ((2.0*result) + (lx/(result*result))) / 3.0;
    }
    return (double)result;
}

double hypot(double x, double y) {
    int ix = get_fp_type(x);
    int iy = get_fp_type(y);

    if (ix == FP_ZERO) return fabs(y);
    if (iy == FP_ZERO) return fabs(x);

    if (ix == FP_INFINITE || iy == FP_INFINITE) return INFINITY;
    if (ix == FP_NAN || iy == FP_NAN) return NAN;
    //long double lx = x;
    //long double ly = y;
    return (double)sqrt(x*x + y*y);
}

double sin(double x) {
    int ix = get_fp_type(x);
    if (ix == FP_ZERO || ix == FP_NAN) return x;
    if (ix == FP_INFINITE) {errno = EDOM; return NAN;}


    x = fmod(x, PI_2X); // now x is on 0°-360° or 0 to 2pi
    if (x < 0) x += PI_2X; // now make negative positive
    double sign = 1;
    if (x > PI_2) { // x > 90°
        if (x < PI) x = PI - x; // x < 180°
        else if (x < PI_3_2) {x -= PI; sign = -1;} // x < 270°
        else {x = PI_2X - x; sign = -1;} // x > 270° x < 360°
    }
    double z = x*x;
    double result = x;
    double previous = 0;
    double tsign = 1;
    double sy = x;
    double sx = 1.0;
    double i = 0;
    while (result != previous) {
        previous = result;
        sy *= z;
        tsign = -tsign;
        sx *= (2*i+2)*(2*i+3);
        result = fma(1.0/sx,tsign*sy,result);
        i++;
    }

    result *= sign;
    return result;
}
double cos(double x) {return sin(x+PI_2);}
double tan(double x) {
    int ix = get_fp_type(x);
    if (ix == FP_ZERO || ix == FP_NAN) return x;
    if (ix == FP_INFINITE) {errno = EDOM; return NAN;}
    long double sinx = sin(x);
    long double cosx = cos(x);
    return (double)(sinx/cosx);
}

double asin(double x) {
    int ix = get_fp_type(x);
    if (ix == FP_ZERO || ix == FP_NAN) return x;
    if (fabs(x) > 1){errno = EDOM; return NAN;}
    if (x == 1.0) return PI_2;
    if (x == -1.0) return -PI_2;
    long double result = x;
    long double previous = 0;
    long double term = x;
    long double i = 0;
    long double z = (long double)x*x;
    while (result != previous) {
        previous = result;
        term *= (((2*i+1)*(2*i+1)) / (2*(i+1)*(2*i+3))) * z;
        result += term;
        i++;
    }
    return (double)result;
}
double acos(double x) {
    if (x == +1.0) return +0.0;
    return asin(PI_2-x);
}

long double latan(long double x) {
    long double sub = 0;
    if (x > 1) {sub = PI_2; x = 1.0L/x;}
    else if (x < -1) {sub = -PI_2; x = 1.0L/-x;}
    
    long double result = x;
    long double previous = 0;
    long double term = x;

    long double z = (long double)x*x;
    long double i = 0;
    while (result != previous) {
        previous = result;
        term = -term * z * ((2*i+1)/(2*i+3));
        result += term;
        i++;
    }
    return sub + result;
}
double atan(double x) {
    int ix = get_fp_type(x);
    if (ix == FP_ZERO || ix == FP_NAN) return x;
    if (ix == FP_INFINITE) return copysign(PI_2, x);
    return (double)latan((long double)x);
}
double atan2(double y, double x) {
    int iy = get_fp_type(y);
    int ix = get_fp_type(x);
    if (ix == FP_NAN || iy == FP_NAN) return NAN;
    if (iy == FP_ZERO) return signbit(x) ? copysign(PI, y) : y;
    if (iy == FP_INFINITE) {
        if (ix == FP_INFINITE) return copysign((signbit(x)) ? 3*PI/4 : copysign(PI/4, y), y);
        return copysign(PI_2, y);
    }
    if (ix == FP_ZERO) {
        return copysign(PI_2, y);
    }
    if (ix == FP_INFINITE) {
        return copysign((signbit(x) ? PI : 0.0), y);
    }
    long double lx = x;
    long double ly = y;
    if (x < 0) {
        if (y >= 0) {
            return (double)(latan(ly/lx)+PI);
        }
        return (double)(latan(ly/lx)-PI);
    }
    return (double)latan(ly/lx);
}

double sinh(double x) {
    int ix = get_fp_type(x);
    if (ix == FP_ZERO || ix == FP_INFINITE || ix == FP_NAN) return x;
    return (exp(x)-exp(-x))/2.0;
}
double cosh(double x) {
    int ix = get_fp_type(x);
    if (ix == FP_ZERO) return 1.0;
    if (ix == FP_INFINITE) return INFINITY;
    if (ix == FP_NAN) return NAN;
    return (exp(x)+exp(-x))/2.0;
}
double tanh(double x) {
    int ix = get_fp_type(x);
    if (ix == FP_ZERO || ix == FP_NAN) return x;
    if (ix == FP_INFINITE) return copysign(1.0,x);

    long double sinh = (exp(x)-exp(-x))/2.0;
    long double cosh = (exp(x)+exp(-x))/2.0;

    return (double)(sinh/cosh);
}

double asinh(double x) {
    int ix = get_fp_type(x);
    if (ix == FP_ZERO || ix == FP_INFINITE || ix == FP_NAN) return x;
    long double result = 0;
    result = log(x+sqrt(x*x+1));
    return (double)result;
}
double acosh(double x) {
    if (isnan(x) || x == INFINITY) return x;
    if (x < 1.0) {errno = EDOM; return NAN;}
    if (x == 1.0) return 0.0;

    long double result = 0;
    result = log(x+sqrt(x*x-1));
    return (double)result;
}
double atanh(double x) {
    double absx = abs(x);
    if (absx == 1.0) {errno = ERANGE; return NAN;}
    if (absx > 1.0) {errno = EDOM; return NAN;}
    if (isnan(x)) return x;
    long double result = 0;
    result = log((1+x)/(1-x))/2.0;
    return (double)result;
}


// float fabsf(float x) {
//     uint32_t bits;
//     memcpy(&bits, &x, sizeof(bits));
//     bits &= ~SIGNAL_MASKF;
//     memcpy(&x, &bits, sizeof(bits));
//     return x;
// }
