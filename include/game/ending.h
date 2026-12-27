#ifndef GAME_ENDING_H
#define GAME_ENDING_H

// Ending, finale and demo functions (0x020443a0 to 0x02048264). Functions without an entry in
// config/eur/original_names.tsv have the parameters that their callers pass.

#include "engine/entity.h"
#include "engine/functions.h"
#include "engine/player.h"

#include "engine/scene_slot.h"

#include "engine/map_state.h"
#include "engine/display_state.h"
#include "engine/effect_state.h"
#include "engine/blend_request.h"
#include "engine/sound/sound_req.h"
#include "game/demo_event_flags.h"
typedef void (*FadeFunc)(BlendRequest *);
extern FadeFunc const fadeModeTable[];        // fadeModeTable
extern u32 plttUploadFadedPendingMask;
#include "engine/palette_buff.h"

#include "engine/cockpit_state.h"
#include "engine/em12_type_masks.h"
#include "engine/pltt_upload_mask.h"
extern VoidFunc const endingFinaleTable[];
extern VoidFunc const finaleDemoTable[];
extern VoidFunc const endingRescueTable[];
extern u16 playerKeysPrev[4];

// Functions of other units that the ending calls
void ComRequest(u8 a);
void selectEndingLink(void);
void ending_link_init(void);
void yousei_move(void);
BOOL ending_msgFinishWait(void);
void subTask_staffroll_setFlagOff(void);
extern const u16 youseiBounds1[];
extern const u16 youseiBounds2[];
extern const u16 youseiBounds3[];
void subTask_staffroll_start_finale(void);
void subTask_staffroll_cutout(void);
s32 CommKeyCheck(u16 keys);
extern "C" {
s32 WXC_GetStateCode(void);
}

#endif
