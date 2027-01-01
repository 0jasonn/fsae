#include "engine/decnum.h"

// DecNum_TwoExp (0x0200a7f8, provisional name): MSL's __two_exp, the decimal digit string of 2^exponent. Small exponents have their
// digits written out; the others are the square of 2^(exponent / 2), times 2 or 5 for an odd exponent.
void DecNum_TwoExp(DecNum *result, s32 exponent) {
    switch (exponent) {
    case -64:
        DecNum_FromString(result, "542101086242752217003726400434970855712890625", -20);
        return;
    case -53:
        DecNum_FromString(result, "11102230246251565404236316680908203125", -16);
        return;
    case -32:
        DecNum_FromString(result, "23283064365386962890625", -10);
        return;
    case -16:
        DecNum_FromString(result, "152587890625", -5);
        return;
    case -8:
        DecNum_FromString(result, "390625", -3);
        return;
    case -7:
        DecNum_FromString(result, "78125", -3);
        return;
    case -6:
        DecNum_FromString(result, "15625", -2);
        return;
    case -5:
        DecNum_FromString(result, "3125", -2);
        return;
    case -4:
        DecNum_FromString(result, "625", -2);
        return;
    case -3:
        DecNum_FromString(result, "125", -1);
        return;
    case -2:
        DecNum_FromString(result, "25", -1);
        return;
    case -1:
        DecNum_FromString(result, "5", -1);
        return;
    case 0:
        DecNum_FromString(result, "1", 0);
        return;
    case 1:
        DecNum_FromString(result, "2", 0);
        return;
    case 2:
        DecNum_FromString(result, "4", 0);
        return;
    case 3:
        DecNum_FromString(result, "8", 0);
        return;
    case 4:
        DecNum_FromString(result, "16", 1);
        return;
    case 5:
        DecNum_FromString(result, "32", 1);
        return;
    case 6:
        DecNum_FromString(result, "64", 1);
        return;
    case 7:
        DecNum_FromString(result, "128", 2);
        return;
    case 8:
        DecNum_FromString(result, "256", 2);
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
                DecNum_FromString(&half, "2", 0);
            } else {
                DecNum_FromString(&half, "5", -1);
            }
            DecNum_Multiply(result, &square, &half);
        }
    }
}
