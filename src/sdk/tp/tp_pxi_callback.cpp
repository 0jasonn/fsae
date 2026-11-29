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

extern "C" void TPi_TpCallback(u32 tag, u32 data, s32 err) {
    u16 word = data;
    u32 command = ((u32)(word & 0x7f00) << 8) >> 16;

    u32 result;
    TpRawSample samples[2];
    TpSample *entry;
    u32 index;

    if (err != 0) {
        data_0212b8e4.errorFlags |= (u16)(1 << command);
        if (data_0212b8e4.callback != NULL) {
            data_0212b8e4.callback(command, 4, 0);
        }
        return;
    }
    if (command == 0x10) {
        data_0212b8e4.latestIndex++;
        if (data_0212b8e4.latestIndex >= data_0212b8e4.bufferSize) {
            data_0212b8e4.latestIndex = 0;
        }
        index = data_0212b8e4.latestIndex;
        samples[1].half[0] = TP_SHARED_SAMPLE[0];
        samples[1].half[1] = TP_SHARED_SAMPLE[1];
        entry = &data_0212b8e4.buffer[index];
        entry->x = samples[1].bits.x;
        entry->y = samples[1].bits.y;
        entry->touch = (u8)samples[1].bits.touch;
        entry->validity = (u8)samples[1].bits.validity;
        if (data_0212b8e4.callback != NULL) {
            data_0212b8e4.callback(command, 0, data_0212b8e4.latestIndex & 0xff);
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
            data_0212b8e4.rawSample[0] = samples[0].bits.x;
            data_0212b8e4.rawSample[1] = samples[0].bits.y;
            data_0212b8e4.rawSample[2] = (u8)samples[0].bits.touch;
            data_0212b8e4.rawSample[3] = (u8)samples[0].bits.validity;
            data_0212b8e4.sampleState = 0;
            break;
        case 1:
            data_0212b8e4.sampleState = 2;
            break;
        case 2:
            data_0212b8e4.sampleState = 0;
            break;
        }
        data_0212b8e4.busyFlags &= (u16)~(1 << command);
        if (data_0212b8e4.callback != NULL) {
            data_0212b8e4.callback(command, 0, 0);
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
        data_0212b8e4.errorFlags |= (u16)(1 << command);
        data_0212b8e4.busyFlags &= (u16)~(1 << command);
        if (data_0212b8e4.callback != NULL) {
            data_0212b8e4.callback(command, result & 0xff, 0);
        }
        return;
    default:
        OS_Terminate();
        return;
    }
}
