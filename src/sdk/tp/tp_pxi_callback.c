#include "global.h"
#include "types.h"
#include "sdk/os/os_terminate.h"
#include "sdk/tp/tp.h"

// Touch sample as the ARM7 writes it to shared memory (0x02ffffaa, two halfwords).
typedef struct TpRawBits {
    u32 x : 12;
    u32 y : 12;
    u32 touch : 1;
    u32 validity : 2;
    u32 pad : 5;
} TpRawBits;

typedef union TpRawSample {
    u16 half[2];
    TpRawBits bits;
} TpRawSample;

#define TP_SHARED_SAMPLE ((volatile u16 *)0x2ffffaa)

// PXI reply function of the touch panel: stores auto samples in the ring buffer or the raw sample, updates the busy and
// error flags and calls the user callback.
void TPi_TpCallback(u32 tag, u32 data, s32 err) {
    u16 word = data;
    u32 command = ((u32)(word & 0x7f00) << 8) >> 16;

    u32 result;
    TpRawSample samples[2];
    TpSample *entry;
    u32 index;

    if (err != 0) {
        tpState.errorFlags |= (u16)(1 << command);
        if (tpState.callback != NULL) {
            tpState.callback(command, 4, 0);
        }
        return;
    }
    if (command == 0x10) {
        tpState.latestIndex++;
        if (tpState.latestIndex >= tpState.bufferSize) {
            tpState.latestIndex = 0;
        }
        index = tpState.latestIndex;
        samples[1].half[0] = TP_SHARED_SAMPLE[0];
        samples[1].half[1] = TP_SHARED_SAMPLE[1];
        entry = &tpState.buffer[index];
        entry->x = samples[1].bits.x;
        entry->y = samples[1].bits.y;
        entry->touch = (u8)samples[1].bits.touch;
        entry->validity = (u8)samples[1].bits.validity;
        if (tpState.callback != NULL) {
            tpState.callback(command, 0, tpState.latestIndex & 0xff);
        }
        return;
    }
    if (!(data & 0x1000000)) {
        return;
    }
    switch (word & 0xff) {
    case 0:
        switch (command) {
        case 0:
            samples[0].half[0] = TP_SHARED_SAMPLE[0];
            samples[0].half[1] = TP_SHARED_SAMPLE[1];
            tpState.rawSample[0] = samples[0].bits.x;
            tpState.rawSample[1] = samples[0].bits.y;
            tpState.rawSample[2] = (u8)samples[0].bits.touch;
            tpState.rawSample[3] = (u8)samples[0].bits.validity;
            tpState.sampleState = 0;
            break;
        case 1:
            tpState.sampleState = 2;
            break;
        case 2:
            tpState.sampleState = 0;
            break;
        }
        tpState.busyFlags &= (u16)~(1 << command);
        if (tpState.callback != NULL) {
            tpState.callback(command, 0, 0);
        }
        return;
    case 4:
        result = 3;
        goto report;
    case 2:
        result = 1;
        goto report;
    case 3:
        result = 2;
    report:
        tpState.errorFlags |= (u16)(1 << command);
        tpState.busyFlags &= (u16)~(1 << command);
        if (tpState.callback != NULL) {
            tpState.callback(command, result & 0xff, 0);
        }
        return;
    default:
        OS_Terminate();
        return;
    }
}
