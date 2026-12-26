#ifndef GAME_ENDING_SCENE_H
#define GAME_ENDING_SCENE_H

// Declarations for the finale/staff roll scene functions (finale_init, demo_01). The scene slot table data_02134d30 is
// declared in engine/scene_slot.h.

#include "engine/entity.h"
#include "engine/functions.h"
#include "engine/player.h"
#include "engine/blend_request.h"
#include "engine/display_state.h"
#include "engine/map_state.h"
#include "engine/effect_state.h"
#include "engine/em12_type_masks.h"
#include "engine/em2f_map_flag.h"

#include "engine/scene_slot.h"
#include "engine/sound/sound_req.h"

#include "engine/palette_buff.h"
#include "game/demo_event_flags.h"

void finale_init(void);  // 0x020450e4
void ComRequest(u8 a);
void yousei_move(void);
void subTask_staffroll_setFlagOff(void);
void subTask_staffroll_start_finale(void);

#endif
