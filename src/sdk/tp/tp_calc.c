#include "types.h"
#include "sdk/tp/tp.h"
#include "sdk/os/os_interrupts.h"

// Hardware divider registers as in tp.c. The denominator is not volatile here: the second store of it is one stm
typedef struct DivRegs {
    volatile u16 control;
    u16 pad_02[7];
    volatile s32 numerator;
    volatile s32 numeratorHigh;
    u64 denominator;
} DivRegs;

#define REG_DIV (*(DivRegs *)0x4000280)
#define REG_DIV_RESULT (*(volatile s32 *)0x40002a0)

static inline void Tp_setDiv(s32 numerator, s32 denominator) {
    REG_DIV.control = 0;
    REG_DIV.numerator = numerator;
    REG_DIV.denominator = (u32)denominator;
}

static inline s32 Tp_getDivResult(void) {
    while (REG_DIV.control & 0x8000) {
    }
    return REG_DIV_RESULT;
}

// TP_CalcCalibrateParam(calibrate, x1, y1, dx1, dy1, x2, y2, dx2, dy2) (0x0201c490): derives the calibration from two touch
// points given as raw ADC coordinates (x, y) and the screen dot position they were taken at (dx, dy). Returns 0 on
// success and 1 when an input or a result is out of range or the two points coincide on an axis
s32 TP_CalcCalibrateParam(TpCalibrateParam *calibrate, u16 x1, u16 y1, u16 dx1, u16 dy1, u16 x2, u16 y2, u16 dx2,
                          u16 dy2) {
    s32 rxWidth;
    s32 dxWidth;
    s32 ryWidth;
    s32 dyWidth;
    s32 tmp;
    u32 savedIrq;

    if (x1 >= 0x1000 || y1 >= 0x1000 || x2 >= 0x1000 || y2 >= 0x1000) {
        return 1;
    }
    if (dx1 >= 0x100 || dx2 >= 0x100 || dy1 >= 0xc0 || dy2 >= 0xc0) {
        return 1;
    }
    if (dx1 == dx2 || dy1 == dy2 || x1 == x2 || y1 == y2) {
        return 1;
    }
    savedIrq = OS_DisableInterrupts();

    rxWidth = x1 - x2;
    dxWidth = dx1 - dx2;
    Tp_setDiv(rxWidth << 8, dxWidth);
    ryWidth = y1 - y2;
    dyWidth = dy1 - dy2;
    tmp = Tp_getDivResult();
    Tp_setDiv(ryWidth << 8, dyWidth);
    if (tmp >= 0x8000 || tmp < -0x8000) {
        OS_RestoreInterrupts(savedIrq);
        return 1;
    }
    calibrate->xDotSize = tmp;
    tmp = (s16)((((x1 + x2) << 8) - calibrate->xDotSize * (dx1 + dx2)) >> 7);
    if (tmp >= 0x8000 || tmp < -0x8000) {
        OS_RestoreInterrupts(savedIrq);
        return 1;
    }
    calibrate->x0 = tmp;
    tmp = Tp_getDivResult();
    OS_RestoreInterrupts(savedIrq);
    if (tmp >= 0x8000 || tmp < -0x8000) {
        return 1;
    }
    calibrate->yDotSize = tmp;
    tmp = (s16)((((y1 + y2) << 8) - calibrate->yDotSize * (dy1 + dy2)) >> 7);
    if (tmp >= 0x8000 || tmp < -0x8000) {
        return 1;
    }
    calibrate->y0 = tmp;
    return 0;
}
