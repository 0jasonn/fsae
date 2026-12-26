#include "types.h"
#include "sdk/os/os_tick.h"

// Part of the system work shared with the ARM7 at 0x02fffc00 that feeds the entropy data
typedef struct OsEntropyWork {
    /* 000 */ u8 unk_000[0x3c];
    /* 03c */ u32 vblankCount;
    /* 040 */ u8 unk_040[0xf4 - 0x40];
    /* 0f4 */ u8 macAddress[6];
    /* 0fa */ u8 unk_0fa[0x1e8 - 0xfa];
    /* 1e8 */ u32 realTimeClock[2];
    /* 1f0 */ u8 unk_1f0[0x390 - 0x1f0];
    /* 390 */ u32 micLastAddress;
    /* 394 */ u16 micSamplingData;
    /* 396 */ u16 unk_396;
    /* 398 */ u16 wirelessRssi;
    /* 39a */ u8 unk_39a[0x3aa - 0x39a];
    /* 3aa */ u16 touchPanel[2];
} OsEntropyWork;

// OS_GetLowEntropyData (0x02019d08): fills eight words with values that change from run to run: scan line, ticks, MAC
// address, VBlank count, 3D status, clock, microphone, touch panel, buttons and wireless signal strength.
// The const work pointer decides the order of the loads.
void OS_GetLowEntropyData(void *buffer) {
    u32 *out = (u32 *)buffer;
    const OsEntropyWork *work = (const OsEntropyWork *)0x02fffc00;
    const u8 *macAddress = work->macAddress;
    u16 vcount = *(volatile u16 *)0x04000006;

    out[0] = (u32)((vcount << 16) | OS_GetTickLo());
    out[1] = (u32)(*(const u16 *)(macAddress + 4) << 16) ^ (u32)OSi_TickCounter;
    out[2] = (u32)(OSi_TickCounter >> 32) ^ *(const u32 *)macAddress ^ work->vblankCount;
    out[2] ^= *(volatile u32 *)0x04000600;
    out[3] = work->realTimeClock[0];
    out[4] = work->realTimeClock[1];
    out[5] = (work->micSamplingData << 16) ^ work->micLastAddress;
    out[6] = (work->touchPanel[0] << 16) | work->touchPanel[1];
    out[7] = (work->wirelessRssi << 16) | (*(volatile u16 *)0x04000130 | *(volatile u16 *)0x02ffffa8);
}
