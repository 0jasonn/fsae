#include "engine/functions.h"
#include "global.h"
#include "actor/object/setcommon.h"
#include "actor/object/yuka_api.h"
#include "actor/object/set12.h"
#include "game/frame_load.h"
#include "actor/object/rc_yuka.h"

// Moving floor (module set12), set object 0x12: moves in the direction its riders pick, and with type bit 7 returns to
// its start when left alone.

void set12_move(Entity *e);
void set12_vanish(Entity *e);
void set12_appear(Entity *e);
void set12_wait(Entity *e);

static const u8 set12_hitbox[] = {0, 0, 0, 0, 0, 0, 24, 24};
// (vgroup id, palette) pairs, stages below 5
static const u16 set12_vgroupIdsA[] = {43, 2, 67, 2, 15, 2, 91, 2, 43, 2, 43, 2, 43, 2};
// (vgroup id, palette) pairs by room, stages 5 and up
static const u16 set12_vgroupIdsB[] = {
    15, 2, 43, 2, 91, 2, 67, 2, 43, 2, 43, 2, 43, 2, 43, 2, 43, 2, 43, 2, 43, 2, 43, 2, 91, 2, 67, 2, 15, 2,
};
// direction by the slot of the move, 0xff = none
static const u8 set12_directionTable[] = {
    0xff, 0, 8, 4, 0x10, 0xff, 0xc, 8, 0x18, 0x1c, 0xff, 0, 0x14, 0x18, 0x10, 0xff,
};

// Animations: frame index, duration, flip and frame bits of every step.
static const u8 set12_anim0[] = {0, 255, 0, 0x80};
static const u8 set12_anim1[] = {1, 255, 0, 0x80};
static const u8 set12_anim2[] = {2, 255, 0, 0x80};
static const u8 set12_anim3[] = {3, 255, 0, 0x80};
static const u8 set12_anim4[] = {4, 255, 0, 0x80};
static const u8 set12_anim5[] = {5, 255, 0, 0x80};
static const u8 set12_anim6[] = {6, 255, 0, 0x80};
static const u8 set12_anim7[] = {7, 255, 0, 0x80};
static const u8 set12_anim8[] = {8, 255, 0, 0x80};
static const u8 set12_anim9[] = {9, 255, 0, 0x80};
static const u8 set12_anim10[] = {10, 255, 0, 0x80};
static const u8 set12_anim11[] = {11, 255, 0, 0x80};
static const u8 set12_anim12[] = {12, 255, 0, 0x80};
static const u8 set12_anim13[] = {13, 255, 0, 0x80};
static const u8 set12_anim14[] = {14, 255, 0, 0x80};
static const u8 set12_anim15[] = {15, 255, 0, 0x80};
static const u8 set12_anim16[] = {16, 255, 0, 0x80};

extern const u8 *const set12_anims[] = {
    set12_anim0, set12_anim1, set12_anim2, set12_anim3, set12_anim4, set12_anim5, set12_anim6, set12_anim7,
    set12_anim8, set12_anim9, set12_anim10, set12_anim11, set12_anim12, set12_anim13, set12_anim14, set12_anim15,
    set12_anim16,
};

// Indexed by e->action
static const EntityFunc set12_stateTable[] = {set12_init, set12_move, set12_vanish, set12_appear, set12_wait};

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
