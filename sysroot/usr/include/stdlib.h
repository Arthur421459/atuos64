#ifndef _STDLIB_H
#define _STDLIB_H
#include <limits.h>

#define EXIT_SUCESS 0
#define EXIT_FAILURE 1
#define LONGBITMASK (1UL << ((sizeof(long)*CHAR_BIT) - 1))

int abs(int x);
long labs(long x);
long long llabs(long long x);
#endif