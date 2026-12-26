#include "engine/decnum.h"

// DecNum_TwoExp (0x0200a7f8, provisional name): MSL's __two_exp, the decimal digit string of 2^exponent. Small exponents are read from
// tables of digit strings; the others are the square of 2^(exponent / 2), times 2 or 5 for an odd exponent.
void DecNum_TwoExp(DecNum *result, s32 exponent) {
    switch (exponent) {
    case -64:
        DecNum_FromString(result, decnumPow2Neg64, -20);
        return;
    case -53:
        DecNum_FromString(result, decnumPow2Neg53, -16);
        return;
    case -32:
        DecNum_FromString(result, decnumPow2Neg32, -10);
        return;
    case -16:
        DecNum_FromString(result, decnumPow2Neg16, -5);
        return;
    case -8:
        DecNum_FromString(result, decnumPow2Neg8, -3);
        return;
    case -7:
        DecNum_FromString(result, decnumPow2Neg7, -3);
        return;
    case -6:
        DecNum_FromString(result, decnumPow2Neg6, -2);
        return;
    case -5:
        DecNum_FromString(result, decnumPow2Neg5, -2);
        return;
    case -4:
        DecNum_FromString(result, decnumPow2Neg4, -2);
        return;
    case -3:
        DecNum_FromString(result, decnumPow2Neg3, -1);
        return;
    case -2:
        DecNum_FromString(result, decnumPow2Neg2, -1);
        return;
    case -1:
        DecNum_FromString(result, decnumPow2Neg1, -1);
        return;
    case 0:
        DecNum_FromString(result, decnumPow2Exp0, 0);
        return;
    case 1:
        DecNum_FromString(result, decnumPow2Exp1, 0);
        return;
    case 2:
        DecNum_FromString(result, decnumPow2Exp2, 0);
        return;
    case 3:
        DecNum_FromString(result, decnumPow2Exp3, 0);
        return;
    case 4:
        DecNum_FromString(result, decnumPow2Exp4, 1);
        return;
    case 5:
        DecNum_FromString(result, decnumPow2Exp5, 1);
        return;
    case 6:
        DecNum_FromString(result, decnumPow2Exp6, 1);
        return;
    case 7:
        DecNum_FromString(result, decnumPow2Exp7, 2);
        return;
    case 8:
        DecNum_FromString(result, decnumPow2Exp8, 2);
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
                DecNum_FromString(&half, decnumPow2Exp1, 0);
            } else {
                DecNum_FromString(&half, decnumPow2Neg1, -1);
            }
            DecNum_Multiply(result, &square, &half);
        }
    }
}
