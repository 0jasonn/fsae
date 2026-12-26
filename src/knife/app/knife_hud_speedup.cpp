#include "engine/functions.h"
#include "global.h"
#include "engine/hud.h"
#include "knife/app/knife_hud_layout.h"
#include "actor/object/set_item_add.h"

// Functions in this file:
//   HudManager::startPowerUpAnim (0x0209e794), startDefenceUpAnim (0x0209e8cc), startSpeedUpAnim (0x0209ea04)

// HudManager::startPowerUpAnim (0x0209e794): starts the status-up marker of a player, sliding between the two
// power-up positions.
void Knife_Hud_HudManager_startPowerUpAnim(void *hud, s32 player) {
    Knife::Hud::HudManager *v = (Knife::Hud::HudManager *)hud;

    v->statusUp[player].kind = 1;
    v->statusUp[player].timer = 0;
    VecFx32 from = hudPowerUpAnimFrom;
    VecFx32 to = hudPowerUpAnimTo;
    KnifeHudInterp_start(&v->statusUp[player].interp, Knife::Interp_VecFx32_Decel, from, to);
}

// HudManager::startDefenceUpAnim (0x0209e8cc): the same between the two defence-up positions.
void Knife_Hud_HudManager_startDefenceUpAnim(void *hud, s32 player) {
    Knife::Hud::HudManager *v = (Knife::Hud::HudManager *)hud;

    v->statusUp[player].kind = 2;
    v->statusUp[player].timer = 0;
    VecFx32 from = hudDefenseUpAnimFrom;
    VecFx32 to = hudDefenseUpAnimTo;
    KnifeHudInterp_start(&v->statusUp[player].interp, Knife::Interp_VecFx32_Decel, from, to);
}

// HudManager::startSpeedUpAnim (0x0209ea04): starts the status-up marker of a player, sliding between the two
// speed-up positions.
void Knife_Hud_HudManager_startSpeedUpAnim(void *hud, s32 player) {
    Knife::Hud::HudManager *v = (Knife::Hud::HudManager *)hud;

    v->statusUp[player].kind = 3;
    v->statusUp[player].timer = 0;
    VecFx32 from = hudSpeedUpAnimFrom;
    VecFx32 to = hudSpeedUpAnimTo;
    KnifeHudInterp_start(&v->statusUp[player].interp, Knife::Interp_VecFx32_Decel, from, to);
}
