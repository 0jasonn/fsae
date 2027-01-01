#ifndef ACTOR_OBJECT_RANKING5_H
#define ACTOR_OBJECT_RANKING5_H

#include "engine/functions.h"
#include "game/rankingsave.h"

// One ranking table entry (4 bytes), rankingEntries[player count]. ranking_getKey reads the rank byte.
typedef struct RankingEntry {
    /* 00 */ u8 playerIndex;
    /* 01 */ u8 rank; // 0 for the best score, equal scores share a rank
    /* 02 */ u16 score;
} RankingEntry;
extern RankingEntry rankingEntries[];

// C++ linkage, as in the original
void ranking_exit(void);          // 0x02055d28, original name ranking_exit()
s32 Save4Swords(u8 slot);         // 0x020490d8, original name Save4Swords(unsigned char)

#endif
