#include "engine/decnum.h"

// DecNum_TwoExp (0x0200a7f8, provisional name): MSL's __two_exp, the decimal digit string of 2^exponent. Small exponents are read from
// tables of digit strings; the others are the square of 2^(exponent / 2), times 2 or 5 for an odd exponent.
void DecNum_TwoExp(DecNum *result, s32 exponent) {
    switch (exponent) {
    case -64:
        DecNum_FromString(result, data_020df9cc, -20);
        return;
    case -53:
        DecNum_FromString(result, data_020df9fc, -16);
        return;
    case -32:
        DecNum_FromString(result, data_020dfa24, -10);
        return;
    case -16:
        DecNum_FromString(result, data_020dfa3c, -5);
        return;
    case -8:
        DecNum_FromString(result, data_020dfa4c, -3);
        return;
    case -7:
        DecNum_FromString(result, data_020dfa54, -3);
        return;
    case -6:
        DecNum_FromString(result, data_020dfa5c, -2);
        return;
    case -5:
        DecNum_FromString(result, data_020dfa64, -2);
        return;
    case -4:
        DecNum_FromString(result, data_020dfa6c, -2);
        return;
    case -3:
        DecNum_FromString(result, data_020dfa70, -1);
        return;
    case -2:
        DecNum_FromString(result, data_020dfa74, -1);
        return;
    case -1:
        DecNum_FromString(result, data_020dfa78, -1);
        return;
    case 0:
        DecNum_FromString(result, data_020dfa7c, 0);
        return;
    case 1:
        DecNum_FromString(result, data_020dfa80, 0);
        return;
    case 2:
        DecNum_FromString(result, data_020dfa84, 0);
        return;
    case 3:
        DecNum_FromString(result, data_020dfa88, 0);
        return;
    case 4:
        DecNum_FromString(result, data_020dfa8c, 1);
        return;
    case 5:
        DecNum_FromString(result, data_020dfa90, 1);
        return;
    case 6:
        DecNum_FromString(result, data_020dfa94, 1);
        return;
    case 7:
        DecNum_FromString(result, data_020dfa98, 2);
        return;
    case 8:
        DecNum_FromString(result, data_020dfa9c, 2);
        return;
    }
    {
        DecNum half;
        DecNum square;

        DecNum_TwoExp(&half, (exponent + (s32)((exponent & 0x80000000u) >> 31)) >> 1); // exponent / 2
        DecNum_Multiply(result, &half, &half);
        if (exponent & 1) {
            square = *result;
            if (exponent > 0) {
                DecNum_FromString(&half, data_020dfa80, 0);
            } else {
                DecNum_FromString(&half, data_020dfa78, -1);
            }
            DecNum_Multiply(result, &square, &half);
        }
    }
}
