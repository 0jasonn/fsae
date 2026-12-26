#ifndef SDK_CARD_CARD_TASK_H
#define SDK_CARD_CARD_TASK_H

#include "sdk/card/card.h"

// The CARD task and resource-lock operations share the same work area.
typedef CardLock CardTaskWork;

// A node of the CARD event listener list (cardEventListeners).
typedef struct CardEventListener {
    struct CardEventListener *next;                  // 0x00
    void *arg;                                       // 0x04
    void (*callback)(void *arg, u32 event, u32 value); // 0x08
} CardEventListener;

typedef u32 (*CardRomReadFunction)(u32 mode, void *destination, u32 romAddress, u32 size);

typedef struct CardRomDmaTask {
    u32 unk_00;               // 0x00
    void (*completion)(u32);  // 0x04
    u32 completionValue;      // 0x08: opaque word passed to completion
    u32 page;                 // 0x0c: current ROM address
    void *destination;        // 0x10
    u32 remaining;            // 0x14
    u32 unk_18;               // 0x18: cleared when a transfer is set up
} CardRomDmaTask;

typedef struct CardRomTransferCore {
    u32 romBase;
    CardRomReadFunction readFunction;
    u32 useICache;
    CardRomDmaTask *activeDmaTask;
    CardRomDmaTask task;      // 0x10: the transfer of CARDi_ReadRom
} CardRomTransferCore;

extern u8 CARDi_CommandArea[];
extern CardRomTransferCore cardRomState;
extern CardEventListener *cardEventListeners; // head of the CARD event listener list (card_notify_event.c)

#ifdef __cplusplus
extern "C" {
#endif
void CARDi_InitCommand(void);
void CARDi_InitRom(void);
void CARDi_CheckRomHashArena(void); // ARM9i CARD initialization helper
void CARDi_EndTask(CardTaskWork *work);
void CARDi_OnFifoRecv(u32 fifo, u32 data, s32 error);
void *CARDi_GetDmaInterface(u32 mode);
void CARDi_RefreshRomCore(void);
void CARDi_DmaReadDone(void);
void CARDi_ReadRomSyncCore(CardTaskWork *work);
void CARDi_RefreshRom(u32 mask);
void CARDi_CheckPulledOutCore(u32 romId);
#ifdef __cplusplus
}
#endif

#endif
