#include "engine/functions.h"
#include "global.h"
#include "knife/app/knife_hud_setactiveplayer.h"

namespace Knife {
namespace Hud {

// HudManager::setActivePlayer(int) (0x0209e31c): a negative player means none. Moves the two equip icons between
// their idle and active positions, or swings them for the new player, and sends the palette of the unactive icon.
void HudManager::setActivePlayer(int player) {
    KnifeHudVars *v = (KnifeHudVars *)this;
    s32 previous;
    EquipIconPositions idle;
    EquipIconPositions active;

    if (player < 0) {
        player = -1;
    }
    previous = v->activePlayer;
    if (previous == player) {
        return;
    }
    idle = knifeHudIconIdlePositions;
    active = knifeHudIconActivePositions;
    v->activePlayer = player;
    if (KnifeApp_isWirelessMode(KnifeApp_getInstance())) {
        Knife_Hud_HudManager_transferUnactiveEquipIconBasePalette(this, 0);
        return;
    }
    if (v->activePlayer < 0) {
        KnifeHudInterp_start(&v->interp[0], Knife::Interp_VecFx32_Linear, idle.pos[0], active.pos[0]);
        KnifeHudInterp_start(&v->interp[1], Knife::Interp_VecFx32_Linear, idle.pos[1], active.pos[1]);
        v->interpStep = 0x400;
        Knife_Hud_HudManager_transferUnactiveEquipIconBasePalette(this, 1);
    } else if (previous < 0 && v->activePlayer >= 0) {
        KnifeHudInterp_start(&v->interp[0], Knife::Interp_VecFx32_Linear, active.pos[0], idle.pos[0]);
        KnifeHudInterp_start(&v->interp[1], Knife::Interp_VecFx32_Linear, active.pos[1], idle.pos[1]);
        v->interpStep = 0x400;
        if (v->activePlayer < 2) {
            Knife_Hud_HudManager_transferUnactiveEquipIconBasePalette(this, 1 - v->activePlayer);
        }
    } else {
        KnifeInterpRefFn first;
        KnifeInterpRefFn second;
        if (v->activePlayer == 0) {
            first = (KnifeInterpRefFn)Knife_Hud_HudManager_interp_EquipIcon;
            second = Knife::Interp_VecFx32_None;
        } else {
            first = Knife::Interp_VecFx32_None;
            second = (KnifeInterpRefFn)Knife_Hud_HudManager_interp_EquipIcon;
        }
        KnifeHudInterp_start(&v->interp[0], first, idle.pos[0], idle.pos[0]);
        KnifeHudInterp_start(&v->interp[1], second, idle.pos[1], idle.pos[1]);
        v->interpStep = 0x199;
        if (v->activePlayer < 2) {
            Knife_Hud_HudManager_transferUnactiveEquipIconBasePalette(this, 1 - v->activePlayer);
        }
    }
}

}
}
