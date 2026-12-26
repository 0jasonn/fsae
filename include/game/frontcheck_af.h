#ifndef GAME_FRONTCHECK_AF_H
#define GAME_FRONTCHECK_AF_H

#include "engine/functions.h"
#include "engine/player.h"
#include "game/shikake.h"


extern s16 frontCheckOffsets[]; // x / y offset pairs in front of the actor, indexed by animationState & 6

extern "C" {
BOOL FrontCheckAF(Entity *e, PlayerData *player); // 0x020233f0, plain name in the original
}

#endif
