#ifndef GAME_COMERROR_H
#define GAME_COMERROR_H

#include "engine/functions.h"
#include "game/keyread.h"

// Data used by the communication error screen (not in engine/functions.h or engine/misc.h yet)
#include "engine/vblank_request.h"
extern u8 savedLocalPlayerIndex;
extern u8 savedLocalPlayerColor;
extern u8 infoTaskTable[];
extern u8 comErrorMsgScreen[];
#include "engine/effect_state.h"
#include "engine/palette_buff.h"

// Declared where functions.h has no prototype yet (plain symbols, extern "C")
extern "C" {
void comerror_init(void);  // 0x02028c44
void comerror_move(void);  // 0x02028e70
}

#endif
