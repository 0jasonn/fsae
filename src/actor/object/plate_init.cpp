#include "engine/functions.h"
#include "actor/object/plate.h"
#include "global.h"
#include "engine/player.h"
#include "engine/local_player_index.h"
#include "game/cockpitdata.h"
#include "ui/stagesel_common.h"

// Plate actor, second unit (module plate). Address -> name:
//   0x02058460 plate_init_058460 (original name plate_init)

// plate_init_058460 (0x02058460): sets up the plate actor of player type2: position under the carried actor, the
// animation and the palette bytes of its sprites (the local player of a wireless game gets its own), then spawns five
// child sets
void plate_init_058460(Entity *e) {
    s32 *tbl;
    s32 palette;
    u8 *dst;

    e->action++;
    e->spriteSettings.draw = 2;
    e->spriteSettings.drawList = 1;
    e->spriteSettings.oamPriority = 0;
    e->parent = playerWork[e->type2].entity;
    e->x.HALF.HI = e->parent->x.HALF.HI;
    plate_posY_set(e);
    tbl = (s32 *)(sselCellBlock + *(s32 *)(sselCellBlock + 0x48));
    if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) && e->parent->type == localPlayerIndex) {
        InitAnimationForceUpdate(e, 6);
        dst = sselCellBlock + tbl[6];
        dst[0xf] = (playerWork[e->type2].paletteBits.color + 8) | 0x80;
        dst[0xa] = dst[0xf];
        dst = sselCellBlock + tbl[11];
        dst[0xf] = (playerWork[e->type2].paletteBits.color + 8) | 0x80;
        dst[0xa] = dst[0xf];
    } else {
        InitAnimationForceUpdate(e, e->parent->type + 2);
        palette = (playerWork[e->type2].paletteBits.color + 8) | 0x80;
        *(u8 *)(sselCellBlock + (tbl + e->type2)[2] + 0xa) = palette;
        palette = (playerWork[e->type2].paletteBits.color + 8) | 0x80;
        *(u8 *)(sselCellBlock + (tbl + e->type2)[7] + 0xa) = palette;
    }
    VPLATE(e)->limit = gameState.playerCounters[e->type2];
    VPLATE(e)->count = 0;
    GetSetWork(13, 3, 0)->parent = e;
    GetSetWork(13, 4, 0)->parent = e;
    GetSetWork(13, 5, 0)->parent = e;
    GetSetWork(13, 6, 0)->parent = e;
    GetSetWork(13, 7, 0)->parent = e;
}
