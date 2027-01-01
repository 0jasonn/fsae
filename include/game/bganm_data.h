#ifndef GAME_BGANM_DATA_H
#define GAME_BGANM_DATA_H

#include "types.h"

// Background animation scripts (game/bganm_data.cpp), run by BgAnm (game/frontcheck.cpp).

// One entry of an animation script: the transfer records to send and the frame time. An entry without records ends
// the script and holds the number of entries to go back.
typedef struct BgAnmEntry {
    const u32 *records; // 0x00: pairs of destination word and resource id (SendBgAnmData)
    u32 time;           // 0x04: time word, decoded by getanmcnt
} BgAnmEntry;

extern const BgAnmEntry *const bgAnmScripts[]; // indexed by the ids of BgAnmInit's list

#endif
