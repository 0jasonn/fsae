#include "engine/functions.h"
#include "global.h"
#include "actor/object/setcommon.h"
#include "actor/object/set12.h"
#include "game/frame_load.h"

void set12_init(Entity *e) {
    const u16 *table;
    const u8 *info;
    u16 spr;
    u32 word;
    if (e->timer != 0) {
        e->action = 4;
    } else {
        e->spriteSettings.b0 = 1;
        e->action++;
    }
    e->timer = 0x1e;
    e->unk_5e.b0 = 1;
    e->unk_2e = 0;
    e->hitbox = set12_hitbox;
    e->speed = (e->type2 + 1) << 6;
    VARS(Vars_Set12, e)->homeX = e->x.HALF.HI;
    VARS(Vars_Set12, e)->homeY = e->y.HALF.HI;
    if (gameState.unk_01 >= 5) {
        info = (const u8 *)bgmIndexTable[gameState.unk_01][gameState.unk_48].frame;
        table = set12_vgroupIdsB;
        e->spriteSettings.b20 = table[info[1] * 2 + 1];
        e->spriteSettings.b16 = e->spriteSettings.b20;
        GetVGroup(e, table[info[1] * 2]);
    } else {
        info = (const u8 *)&gameState;
        table = set12_vgroupIdsA;
        e->spriteSettings.b20 = table[gameState.unk_01 * 2 + 1];
        e->spriteSettings.b16 = e->spriteSettings.b20;
        GetVGroup(e, table[info[1] * 2]);
    }
    InitAnimationForceUpdate(e, 0);
}
