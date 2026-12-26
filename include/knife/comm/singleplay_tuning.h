#ifndef KNIFE_COMM_SINGLEPLAY_TUNING_H
#define KNIFE_COMM_SINGLEPLAY_TUNING_H

#include "types.h"

// Tuning values of the partner logic (rodata). The field names follow the code that reads them (provisional).
typedef struct SinglePlayTuning {
    u8 warpZoneFrames;        // 0x00: limit of warpZoneCount
    u8 moveMode2StateArg;     // 0x01: stateArg0 of partner state 0xc
    u8 unk_02;
    u8 stopWarpFrames;        // 0x03: limit of stopWarpCount
    u16 formationStateArg;    // 0x04: stateArg0 of states 0x11 and 0x12
    u8 unk_06[4];
    u16 moveObjStateArg;      // 0x0a: stateArg0 of states 8 and 9 (pushing an object)
    u8 unk_0c[0xc];
    s16 nearRange;            // 0x18: nearRangeX and nearRangeY
    u8 unk_1a[2];
    s16 stopSpeedMax;         // 0x1c: below this speed the partner is placed on the leader (floor type 0x6c)
    s16 arriveDistance;       // 0x1e
    s16 stepOffset;           // 0x20
    s16 cellAlignMax;         // 0x22: distance to the middle of the cell
    s16 em30RangeY;           // 0x24: range of an Em30 that can be attacked
    s16 em30RangeX;           // 0x26
    s16 probeDistance;        // 0x28: how far UpdateNear probes the four directions
    u16 knockbackStateArg;    // 0x2a: stateArg0 of state 0x10
    u8 unk_2c[2];
    s16 followLogMin;         // 0x2e: distance to the logged position that needs a key press
    u8 unk_30[2];
    u16 formation2pStateArg;  // 0x32: formationStateArg of UpdateFormationMode2p
    u16 nearKnockbackStateArg; // 0x34: knockbackStateArg while the pair is close
} SinglePlayTuning;

// One entry; unsized on purpose, a sized object changes the order of the loads. The code was built with two views of the
// table: files that need the loads kept behind other stores define SINGLE_PLAY_TUNING_CONST as empty before the includes.
#ifndef SINGLE_PLAY_TUNING_CONST
#define SINGLE_PLAY_TUNING_CONST const
#endif
extern SINGLE_PLAY_TUNING_CONST SinglePlayTuning singlePlayTuning[];

#endif
