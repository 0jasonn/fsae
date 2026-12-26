#ifndef ENGINE_MISC_H
#define ENGINE_MISC_H

#include "engine/entity.h"
#include "engine/player.h"


#include "engine/obj_list.h"
#include "engine/task_state.h"
#include "engine/sound/sound_req.h"
#include "game/demo_event_flags.h"

// Palette fade state of the opening and, in the same block, the tile rectangle of the title dialog
typedef struct PaletteFade {
    /* 00 */ u8 fadeActive;
    /* 01 */ u8 unk_1;
    /* 02 */ u16 fadeLevel; // multiple of 8, 0..0xc0
    /* 04 */ s8 dialogX; // title dialog, in tiles (getDialogXYZWH)
    /* 05 */ s8 dialogY;
    /* 06 */ s8 dialogWidth;
    /* 07 */ s8 dialogHeight;
    /* 08 */ s32 bufferSelect; // nonzero: openingBgScreen is uploaded, zero: fadedBgScreen
} PaletteFade;
extern PaletteFade paletteFade;

#include "engine/blend_request.h"

#include "engine/display_state.h"

#include "engine/map_state.h"

#include "engine/effect_state.h"

#include "engine/scene_slot.h"
extern const u8 opdemoScript[];

#include "engine/palette_buff.h"
extern u16 fadedBgScreen[];
extern const VoidFunc openingSceneTable[];
extern const u16 mistStepTable[];
extern const u32 titleDialogBlock;
#include "engine/frame_counter.h"
#include "engine/cockpit_state.h"
#include "engine/em2f_map_flag.h"
extern const VoidFunc openingTaskTable[];



#endif
