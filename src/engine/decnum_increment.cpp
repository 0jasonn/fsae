#include "engine/decnum.h"

// Carry through the kept digits, increasing the exponent on an all-nine prefix.
void DecNum_Increment(DecNum *self, s32 keep) {
    u8 *first = self->digits;
    u8 *digit = first + keep - 1;

    for (;;) {
        if (*digit < 9) {
            *digit += 1;
            return;
        }
        if (digit == first) {
            *digit = 1;
            self->exponent++;
            return;
        }
        *digit-- = 0;
    }
}
