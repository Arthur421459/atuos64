#include <stdlib.h>
int abs(int x) {
    return (x >> 31) ? -x : x;
}
long labs(long x) {
    return (x >> 31) ? -x : x;
}
long long llabs(long long x) {
    return (x >> 63) ? -x : x;
}