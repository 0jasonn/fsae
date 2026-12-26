#ifndef SDK_OS_PAIR_BLOCK_H
#define SDK_OS_PAIR_BLOCK_H

#include "global.h"
#include "types.h"

// Block at OSi_DeliverArgState: the write cursor at +0, flags at +4 (bit 0 selects the pair) and the buffer at +8.
typedef struct PairBlock {
    u8 *cursor;
    u32 flags;
    void *pair;
} PairBlock;

// Start of the 0x300-byte pair buffer: a 64-bit value (the pair itself), a kind byte, a 16-bit value copied from the
// shared area at 0x02ffe010 and the CRC16 of the whole buffer (computed with the CRC field cleared).
typedef struct PairBufferHeader {
    u64 titleId;       // 0x00
    u8 unk_08;      // 0x08
    u8 stateFlags;        // 0x09: bit 0 is cleared by OS_DecodeDeliverArg, OS_EncodeDeliverArg stores 3
    u16 makerCode;     // 0x0a
    u16 unk_0c[2];  // 0x0c
    u16 crc;        // 0x10
} PairBufferHeader;

extern PairBlock OSi_DeliverArgState;
extern u64 OSi_TitleIdLastEncoded; // copy of the first 8 bytes of the pair buffer taken by OS_EncodeDeliverArg
// Title ID of the previous application (outside the ARM9 image, an absolute linker symbol at 0x021bfae0).
extern u64 OSi_PrevTitleId;

// The deliver-argument module (0x02019c0c .. 0x02019d08): OS_DecodeDeliverArg, OS_SetDeliverArgStateInvalid (clears flags; the dsd name
// does not fit what it does), OS_GetTitleIdFromDeliverArg, OS_IsValidDeliverArg.
#ifdef __cplusplus
extern "C" {
#endif
s32 OS_EncodeDeliverArg(void); // src/sdk/os/os_pair_commit.c
void OS_SetDeliverArgStateInvalid(void);
BOOL OS_IsValidDeliverArg(void);
u64 OSi_FindTitleIdInList(u64 a, u64 b); // ARM9 external helper outside the linked image (called by OSi_InitPrevTitleId)
#ifdef __cplusplus
}
#endif

#endif
