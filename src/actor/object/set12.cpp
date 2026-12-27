#include "engine/functions.h"
#include "global.h"
#include "actor/object/setcommon.h"
#include "actor/object/yuka_api.h"
#include "actor/object/set12.h"
#include "game/frame_load.h"
#include "actor/object/rc_yuka.h"

// Moving floor (module set12), set object 0x12: moves in the direction its riders pick, and with type bit 7 returns to
// its start when left alone.

// Updates the riders (yukaCheck), runs the handler of the current action and clears requestBits.
void Set12(Entity *e) {
    if (VARS(Vars_Set12, e)->isPresent != 0) {
        if (!(flagBits[e->type & 0x1f] & em12_typeMasks[e->areaIndex])) {
            VARS(Vars_Set12, e)->isPresent = 0;
        }
    }
    if (e->action != 4) {
        yukaCheck(e);
    }
    set12_stateTable[e->action](e);
    VARS(Vars_Set12, e)->requestBits = 0;
}

// Sets the speed from type2, remembers the start position and loads the graphics of the stage. With timer set it starts
// hidden and waits for its flag.
void set12_init(Entity *e) {
    const u16 *table;
    const u8 *info;
    u16 spr;
    u32 word;
    if (e->timer != 0) {
        e->action = 4;
    } else {
        e->spriteSettings.draw = 1;
        e->action++;
    }
    e->timer = 0x1e;
    e->drawFlags.sortPriority = 1;
    e->groundFxOffsetY = 0;
    e->hitbox = set12_hitbox;
    e->speed = (e->type2 + 1) << 6;
    VARS(Vars_Set12, e)->homeX = e->x.HALF.HI;
    VARS(Vars_Set12, e)->homeY = e->y.HALF.HI;
    if (gameState.stageNo >= 5) {
        info = (const u8 *)bgmIndexTable[gameState.stageNo][gameState.floorNo].frame;
        table = set12_vgroupIdsB;
        e->spriteSettings.basePalette = table[info[1] * 2 + 1];
        e->spriteSettings.palette = e->spriteSettings.basePalette;
        GetVGroup(e, table[info[1] * 2]);
    } else {
        info = (const u8 *)&gameState;
        table = set12_vgroupIdsA;
        e->spriteSettings.basePalette = table[gameState.stageNo * 2 + 1];
        e->spriteSettings.palette = e->spriteSettings.basePalette;
        GetVGroup(e, table[info[1] * 2]);
    }
    InitAnimationForceUpdate(e, 0);
}

// Moves in the direction of requestBits bits 4 to 7. With type bit 7: away from home, without riders and with its flag
// set, it starts to disappear.
void set12_move(Entity *e) {
    u8 slot;

    if (e->type & 0x80) {
        if (VARS(Vars_Set12, e)->isPresent == 0) {
            if (!(e->x.HALF.HI == VARS(Vars_Set12, e)->homeX && e->y.HALF.HI == VARS(Vars_Set12, e)->homeY)) {
                if (flagBits[e->type & 0x1f] & em12_typeMasks[e->areaIndex]) {
                    if ((u8)(VARS(Vars_Set12, e)->requestBits & 0xf) == 0) {
                        e->action = e->action + 1;
                        e->timer = 0x2d;
                        VARS(Vars_Set12, e)->isPresent = 1;
                        InitAnimationForceUpdate(e, 1);
                        return;
                    }
                }
            }
        }
    }

    slot = (VARS(Vars_Set12, e)->requestBits & 0xf0) >> 4;
    e->direction = set12_directionTable[slot];
    if (e->direction != 0xff) {
        rc_yukaMove(e);
    }
    if (slot != VARS(Vars_Set12, e)->lastSlot && (slot & (slot ^ VARS(Vars_Set12, e)->lastSlot)) != 0) {
        EnqueueSFX(0x12);
    }
    VARS(Vars_Set12, e)->lastSlot = slot;
    InitAnimationForceUpdate(e, slot + 1);
}

// Blinks for 0x2d frames, then goes back to the start position.
void set12_vanish(Entity *e) {
    e->timer = e->timer - 1;
    if (e->timer != 0) {
        e->spriteSettings.draw = e->spriteSettings.draw ^ 1;
        return;
    }
    e->timer = 0x2d;
    e->action = e->action + 1;
    e->x.HALF.HI = VARS(Vars_Set12, e)->homeX;
    e->y.HALF.HI = VARS(Vars_Set12, e)->homeY;
}

// Blinks for 0x2d frames, then can move again.
void set12_appear(Entity *e) {
    e->timer = e->timer - 1;
    if (e->timer != 0) {
        e->spriteSettings.draw = e->spriteSettings.draw ^ 1;
        return;
    }
    e->action = 1;
    VARS(Vars_Set12, e)->isPresent = 0;
    e->spriteSettings.draw = 1;
}

// Waits for its flag, then appears.
void set12_wait(Entity *e) {
    u8 nextAction;

    if (flagBits[e->type & 0x1f] & em12_typeMasks[e->areaIndex]) {
        nextAction = e->action - 1;
        e->timer = 0x2d;
        e->action = nextAction;
    }
}
