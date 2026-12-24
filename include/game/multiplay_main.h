#ifndef GAME_MULTIPLAY_MAIN_H
#define GAME_MULTIPLAY_MAIN_H

#include "engine/functions.h"
#include "game/multiplay.h"
#include "knife/comm/comm.h"

extern "C" {
void func_02083fb8(void); // thumb
#include "actor/object/rader.h" // radarRefresh
void SoundInit(void);
}

// C++ linkage (mangled in symbols.txt)
void Encounter(void);
void ShikakeMove(void);
int warp_check(void);
void WarpPlayer(void);

// Game over scene of the multiplay mode, 0x02048948.
void multiplay_gameover(void);

// CalcItemLevel has C++ linkage (original CalcItemLevel()), 0x0207c26c.
void CalcItemLevel(void);

// StopBlockManager has C++ linkage (original StopBlockManager()), 0x0204e958.
void StopBlockManager(void);

#endif
