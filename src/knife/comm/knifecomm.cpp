// Player group word and AID helpers (0x020ae318-0x020ae540, module knifecomm): player numbers and AIDs of a group,
// the player mask of the group word and the AID conversion map.

#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "ui/widget/knifecomm.h"
#include "sdk/os/os_terminate.h"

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

// Player number of each AID and AID of each player number, one row per group type (bits 4-6 of the group word)
static const s32 playerNoByAidTable[][4] = {
    {0, 1, 2, 3},
    {0, 1, 3, 2},
    {0, 2, 1, 3},
    {0, 2, 3, 1},
    {0, 3, 1, 2},
    {0, 3, 2, 1},
};
static const s32 aidByPlayerNoTable[][4] = {
    {0, 1, 2, 3},
    {0, 1, 3, 2},
    {0, 2, 1, 3},
    {0, 3, 1, 2},
    {0, 2, 3, 1},
    {0, 3, 2, 1},
};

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

// With playerNo 0 resets the group word to the single player mask 1, type 0; otherwise adds playerNo to the player
// mask. (Provisional name.)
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

// AID conversion map of two players, indexed by the AID of the second one
static const s32 aidConvMapTwoPlayers[] = {0, 0, 2, 3};

namespace Knife {
namespace Comm {

// Returns which AID conversion map fits the count players whose AIDs are aids[1..]: 0 for up to one, a table value for
// two, else picked by the order of aids[1] and aids[2].
int GetAIDConvMap(int count, const int *aids) {
    if (count <= 0) return 0;
    if (count == 1) return 0;
    if (count == 2) return aidConvMapTwoPlayers[aids[1]];

    switch (aids[1]) {
    case 1:
        switch (aids[2]) {
        case 2: return 0;
        default: return 1;
        }
    case 2: return aids[2] == 1 ? 2 : 4;
    case 3: return aids[2] == 1 ? 3 : 5;
    default: OS_Terminate(); return 0;
    }
}

}
}
