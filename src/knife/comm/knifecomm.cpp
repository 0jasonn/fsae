#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "ui/widget/knifecomm.h"

// Functions in this file (original names from the debug build):
//   Knife::Comm::GetPlayerNoByAID (0x020ae318), Knife::Comm::GetAIDByPlayerNo (0x020ae338),
//   Knife_Comm_setPlayerBit (0x020ae358, provisional name Knife_Comm_setPlayerBit: sets a player bit in the group word),
// Knife::Comm::GetAIDConvMap (0x020ae4a4) is parked in scratch/agentF/nonmatching/Knife_Comm_GetAIDConvMap.cpp

extern "C" {
s32 Knife_Comm_GetPlayerNoByAID(s32 aid, const void *groupInfo);
s32 Knife_Comm_GetAIDByPlayerNo(s32 playerNo, const void *groupInfo);
void Knife_Comm_setPlayerBit(s32 playerNo, u32 *groupWord);
u32 MATH_CountPopulation(u32 bits);
}

// Group word: low nibble = the players of the group as a bit mask, bits 4-6 = the group type
typedef struct KnifeGroupWord {
    u32 playerMask : 4;
    u32 groupType : 3;
    u32 unk : 25;
} KnifeGroupWord;

// Lookup tables in rodata: one row of four values per group type (the type is bits 4-6 of the group word)
extern const s32 playerNoByAidTable[][4];
extern const s32 aidByPlayerNoTable[][4];

// Knife::Comm::GetPlayerNoByAID (0x020ae318): player number of an AID in the group
s32 Knife_Comm_GetPlayerNoByAID(s32 aid, const void *groupInfo) {
    u32 groupType;

    groupType = ((u32 *)groupInfo)[0] << 25 >> 29;
    return playerNoByAidTable[groupType][aid];
}

// Knife::Comm::GetAIDByPlayerNo (0x020ae338): AID of a player number in the group
s32 Knife_Comm_GetAIDByPlayerNo(s32 playerNo, const void *groupInfo) {
    u32 groupType;

    groupType = ((u32 *)groupInfo)[0] << 25 >> 29;
    return aidByPlayerNoTable[groupType][playerNo];
}

// Knife_Comm_setPlayerBit (0x020ae358): with playerNo 0 resets the group word to the single player mask 1, type 0;
// otherwise adds playerNo to the player mask
void Knife_Comm_setPlayerBit(s32 playerNo, u32 *groupWord) {
    KnifeGroupWord *g;
    u32 mask;

    g = (KnifeGroupWord *)groupWord;
    if (playerNo == 0) {
        g->playerMask = 1;
        g->groupType = 0;
        return;
    }
    MATH_CountPopulation(g->playerMask);
    mask = (1 << playerNo) | g->playerMask;
    g->playerMask = mask;
}

// knifecomm_2: function Knife_Comm_removePlayerFromGroup (0x020ae3b0), provisional name Knife_Comm_removePlayerFromGroup. Next to the
// group word helpers of knifecomm.cpp (Knife_Comm_setPlayerBit at 0x020ae358).

// Group word: player mask (bits 0-3), group type (bits 4-6), complete flag (bit 7)
typedef struct KnifeGroupWordF {
    u32 playerMask : 4;
    u32 groupType : 3;
    u32 complete : 1;
    u32 unk : 24;
} KnifeGroupWordF;

// Knife_Comm_removePlayerFromGroup(playerNo, groupWord) (0x020ae3b0, provisional name): playerNo 0 clears the player mask
// and the group type. Otherwise the player's bit is cleared in the player mask; when the group is complete (bit 7), the
// AIDs of the four slots are reordered so that the removed player's slot is last, and the group type is set from the
// conversion map of the remaining players.
void Knife_Comm_removePlayerFromGroup(s32 playerNo, u32 *groupWord) {
    KnifeGroupWordF *g;
    u32 arr[4];
    s32 count;
    s32 slot;
    s32 i;
    u32 mask;

    g = (KnifeGroupWordF *)groupWord;
    if (playerNo == 0) {
        g->playerMask = 0;
        g->groupType = 0;
        return;
    }
    count = MATH_CountPopulation(g->playerMask);
    slot = Knife_Comm_GetPlayerNoByAID(playerNo, groupWord);
    mask = g->playerMask & ~(1u << playerNo);
    g->playerMask = mask;
    if (g->complete == 0) {
        return;
    }
    for (i = 0; i < 4; i++) {
        arr[i] = Knife_Comm_GetAIDByPlayerNo(i, groupWord);
    }
    while (slot < count - 1) {
        u32 tmp = arr[slot];
        arr[slot] = arr[slot + 1];
        arr[slot + 1] = tmp;
        slot++;
    }
    g->groupType = Knife::Comm::GetAIDConvMap(count - 1, (const int *)arr);
}
