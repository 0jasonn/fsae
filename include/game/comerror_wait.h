#ifndef GAME_COMERROR_WAIT_H
#define GAME_COMERROR_WAIT_H

#include "engine/functions.h"
#include "game/ending.h"
#include "game/multiplay_main.h"

#include "engine/palette_buff.h"
#include "engine/sound/sound_req.h"

void subtask_dispReset(bool on); // original subtask_dispReset(bool), 0x0209aa2c

// 0x02028b58, original comerror_wait()
void comerror_wait(void);

#endif
