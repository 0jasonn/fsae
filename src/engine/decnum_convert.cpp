#include "engine/decnum.h"

// Writes `value` as decimal digits (most significant first) and sets the exponent of the last digit.
void DecNum_FromU64(DecNum *self, u64 value) {
    u8 *left;
    u8 *right;

    ((u8 *)self)[0] = 0;
    self->count = 0;
    while (value != 0) {
        self->digits[self->count++] = (u8)(value % 10);
        value /= 10;
    }

    left = self->digits;
    right = left + self->count - 1;
    while (left < right) {
        u8 t = *left;
        *left = *right;
        *right = t;
        left++;
        right--;
    }
    self->exponent = self->count - 1;
}

// out = x * y on decimal digit strings (schoolbook convolution), keeping 32 digits, rounded half to even.
void DecNum_Multiply(DecNum *result, const DecNum *x, const DecNum *y) {
    u32 accumulator = 0;
    u8 mantissa[0x40];
    s32 i = x->count + y->count - 1;
    u8 *ip = mantissa + i + 1;
    u8 *ep = ip;

    ((u8 *)result)[0] = 0;

    for (; i > 0; i--) {
        s32 k = y->count - 1;
        s32 j = i - k - 1;
        s32 l;
        s32 t;
        const u8 *jp;
        const u8 *kp;

        if (j < 0) {
            j = 0;
            k = i - 1;
        }
        jp = x->digits + j;
        kp = y->digits + k;
        l = k + 1;
        t = x->count - j;
        if (l > t) {
            l = t;
        }

        for (; l > 0; l--, ++jp, --kp) {
            accumulator += *jp * *kp;
        }

        *--ip = (u8)(accumulator % 10);
        accumulator /= 10;
    }

    result->exponent = (s16)(x->exponent + y->exponent);

    if (accumulator != 0) {
        *--ip = (u8)accumulator;
        result->exponent++;
    }

    for (i = 0; i < 0x20 && ip < ep; i++, ip++) {
        result->digits[i] = *ip;
    }
    result->count = (u8)i;

    if (ip < ep && *ip >= 5) {
        if (*ip == 5) {
            u8 *p = ip + 1;
            for (; p < ep; p++) {
                if (*p != 0) {
                    goto round;
                }
            }
            if ((ip[-1] & 1) == 0) {
                return;
            }
        }
    round:
        DecNum_Increment(result, result->count);
    }
}
