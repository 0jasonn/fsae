#include "engine/functions.h"
#include "engine/player.h"
#include "global.h"
#include "actor/object/setcommon.h"
#include "actor/object/set16.h"
#include "actor/object/ido.h"
#include "actor/object/pot.h"
#include "game/frame_load.h"

void set16_init(Entity *e) {
    Vars_Set16Init *vars;
    const u8 *info;
    const u16 *table;
    u16 value;

    vars = VARS(Vars_Set16Init, e);
    e->unk_5e.b0 = 1;
    e->unk_2e = 0;
    e->hitbox = set16HitboxTable[e->type];
    e->speed = 0x100;
    e->action++;

    info = GetInfoAdrs(e->areaIndex, e->type2);
    vars->infoCursor = info;
    vars->infoBase = info;
    vars->counter = 0;
    if (*(u16 *)info == 0xfffe) {
        value = *(u16 *)(info + 2);
        info += 4;
        vars->infoCursor = info;
        vars->infoBase = info;
        vars->counter = value;
    }

    if (e->timer != 0) {
        vars->requestBits = ParseTypeBits(e->timer);
    } else {
        vars->requestBits = 0;
    }

    if (gameState.unk_01 >= 5) {
        info = (const u8 *)bgmIndexTable[gameState.unk_01][gameState.unk_48].frame;
        table = set16VgroupTable;
        e->spriteSettings.b20 = table[info[1] * 2 + 1];
        e->spriteSettings.b16 = e->spriteSettings.b20;
        GetVGroup(e, table[info[1] * 2]);
    } else {
        info = (const u8 *)&gameState;
        table = set16VgroupIds;
        e->spriteSettings.b20 = table[gameState.unk_01 * 2 + 1];
        e->spriteSettings.b16 = e->spriteSettings.b20;
        GetVGroup(e, table[info[1] * 2]);
    }
    ido_getNextInfo(e);
    InitAnimationForceUpdate(e, e->type);
}
