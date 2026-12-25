#ifndef SDK_MATH_MATH_MINMAX_H
#define SDK_MATH_MATH_MINMAX_H

static inline int MATH_IMax(int a, int b) {
    return a >= b ? a : b;
}

static inline int MATH_IMin(int a, int b) {
    return a <= b ? a : b;
}

#endif
