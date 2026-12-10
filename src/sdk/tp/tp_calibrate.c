// TP_GetCalibratedPoint (0x0201c67c): matches with data_0212b900 as TpCalibration (const pointer local), touch stored before the zero test.
#include "global.h"
#include "types.h"
#include "sdk/tp/tp.h"
#include "sdk/os/os_interrupts.h"
// TP_GetCalibratedPoint(out, raw) (0x0201c67c): converts a raw sample to screen coordinates (x 0..255, y 0..191) with the
// calibration; without calibration the sample is copied unchanged, and an untouched sample gets zero coordinates.
#pragma opt_propagation off
void TP_GetCalibratedPoint(TpSample *out, const TpSample *raw) {
    u32 touch;
    s32 value;
    const TpCalibration *cal;

    if (data_0212b8e4.calibrated == 0) {
        *out = *raw;
        return;
    }
    touch = raw->touch;
    out->validity = raw->validity;
    out->touch = touch;
    cal = &data_0212b900;
    if (touch == 0) {
        out->x = 0;
        out->y = 0;
        return;
    }
    out->x = (((s64)(raw->x << 2) - cal->x0) * cal->xScale) >> 22;
    value = (s16)out->x;
    if (value < 0) {
        out->x = 0;
    } else if (value > 0xff) {
        out->x = 0xff;
    }
    out->y = (((s64)(raw->y << 2) - cal->y0) * cal->yScale) >> 22;
    value = (s16)out->y;
    if (value < 0) {
        out->y = 0;
    } else if (value > 0xbf) {
        out->y = 0xbf;
    }
}
