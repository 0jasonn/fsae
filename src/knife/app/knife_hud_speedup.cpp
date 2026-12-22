#include "engine/functions.h"
#include "global.h"
#include "engine/hud.h"
#include "knife/app/knife_hud_layout.h"
#include "actor/object/set_item_add.h"

// Functions in this file:
//   HudManager::startSpeedUpAnim (0x0209ea04)

// HudManager::startSpeedUpAnim (0x0209ea04): starts the status-up marker of a player, sliding between the two
// speed-up positions.
void Knife_Hud_HudManager_startSpeedUpAnim(void *hud, s32 player) {
    KnifeHudVars *v = (KnifeHudVars *)hud;

    v->statusUp[player].unk_00 = 3;
    v->statusUp[player].unk_04 = 0;
    VecFx32 from = data_020ddd14;
    VecFx32 to = data_020ddd20;
    KnifeHudInterp_start(&v->statusUp[player].interp, Knife::Interp_VecFx32_Decel, from, to);
}
