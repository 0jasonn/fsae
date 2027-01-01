#include "engine/functions.h"
#include "global.h"
#include "actor/object/setcommon.h"
#include "engine/player.h"
#include "actor/object/set16.h"
#include "actor/object/ido.h"
#include "actor/object/pot.h"
#include "game/frame_load.h"
#include "engine/frame_counter.h"
#include "engine/em12_type_masks.h"

// Moving floor on a script (module set16), set object 0x16: appears when its switch flags are set and follows the
// movement script of the ido module.

typedef struct Vars_Set16 {
    /* 00 */ u8 unk_00[0x70];
    /* 70 */ s32 counter; // frames left before the actor is removed
} Vars_Set16;

void ido_up(Entity *e);
void ido_right(Entity *e);
void ido_down(Entity *e);
void ido_left(Entity *e);
void ido_wait(Entity *e);
void set16_wait(Entity *e);
void set16_move(Entity *e);

// indexed by e->subAction
static const EntityFunc set16_subActionTable[] = {ido_up, ido_right, ido_down, ido_left, ido_wait};
static const u8 set16_hitbox0[] = {0, 0, 0, 0, 0, 0, 8, 8};
static const u8 set16_hitbox11[] = {0, 0, 0, 0, 0, 0, 4, 8};
static const u8 set16_hitbox7[] = {0, 0, 0, 0, 0, 0, 16, 24};

// Animations: frame index, duration, flip and frame bits of every step.
static const u8 set16_anim0[] = {0, 255, 0, 0x80};
static const u8 set16_anim1[] = {1, 255, 0, 0x80};
static const u8 set16_anim2[] = {2, 255, 0, 0x80};
static const u8 set16_anim3[] = {3, 255, 0, 0x80};
static const u8 set16_anim4[] = {4, 255, 0, 0x80};
static const u8 set16_anim5[] = {5, 255, 0, 0x80};
static const u8 set16_anim6[] = {6, 255, 0, 0x80};
static const u8 set16_anim7[] = {7, 255, 0, 0x80};
static const u8 set16_anim8[] = {8, 255, 0, 0x80};
static const u8 set16_anim9[] = {9, 255, 0, 0x80};
static const u8 set16_anim10[] = {10, 255, 0, 0x80};
static const u8 set16_anim11[] = {11, 255, 0, 0x80};

static const u8 set16_hitbox6[] = {0, 0, 0, 0, 0, 0, 24, 8};
// (vgroup id, palette) pairs by room, stages 5 and up
static const u16 set16VgroupTable[] = {
    15, 5, 43, 5, 91, 5, 67, 5, 43, 5, 43, 5, 43, 5, 43, 5, 43, 5, 43, 5, 43, 5, 43, 5, 91, 5, 67, 5, 15, 5,
};
static const u8 set16_hitbox1[] = {0, 0, 0, 0, 0, 0, 16, 16};
static const u8 set16_hitbox2[] = {0, 0, 0, 0, 0, 0, 24, 24};
static const u8 set16_hitbox3[] = {0, 0, 0, 0, 0, 0, 8, 16};
static const u8 set16_hitbox4[] = {0, 0, 0, 0, 0, 0, 16, 8};
static const u8 set16_hitbox5[] = {0, 0, 0, 0, 0, 0, 8, 24};
static const u8 set16_hitbox10[] = {0, 0, 0, 0, 0, 0, 8, 4};
static const EntityFunc set16_stateTable[] = {set16_init, set16_wait, set16_move}; // indexed by e->action
static const u8 set16_hitbox8[] = {0, 0, 0, 0, 0, 0, 24, 16};
static const u8 set16_hitbox9[] = {0, 0, 0, 0, 0, 0, 4, 4};
// hitbox per e->type
static const u8 *const set16HitboxTable[] = {
    set16_hitbox0, set16_hitbox1, set16_hitbox2, set16_hitbox3, set16_hitbox4, set16_hitbox5, set16_hitbox6,
    set16_hitbox7, set16_hitbox8, set16_hitbox9, set16_hitbox10, set16_hitbox11,
};
// (vgroup id, palette) pairs, stages below 5
static const u16 set16VgroupIds[] = {43, 5, 67, 5, 15, 5, 91, 5, 43, 5, 43, 5, 43, 5};
extern const u8 *const set16_anims[] = {
    set16_anim0, set16_anim1, set16_anim2, set16_anim3, set16_anim4, set16_anim5, set16_anim6, set16_anim7,
    set16_anim8, set16_anim9, set16_anim10, set16_anim11,
};

// Counts down the life time, blinking at the end, and runs the handler of the current action.
void Set16(Entity *e) {
    if (VARS(Vars_Set16, e)->counter != 0) {
        VARS(Vars_Set16, e)->counter = VARS(Vars_Set16, e)->counter - 1;
        if (VARS(Vars_Set16, e)->counter == 0) {
            PutObjWork(e);
            return;
        }
        if ((u32)VARS(Vars_Set16, e)->counter < 0x10) {
            e->spriteSettings.draw = (frameCounter.frame & 0x2) >> 1;
        }
    }
    set16_stateTable[e->action](e);
}

// Reads the movement script (a leading 0xfffe record gives a life time) and the type bits of timer, loads the graphics
// of the stage.
void set16_init(Entity *e) {
    Vars_Set16Init *vars;
    const u8 *info;
    const u16 *table;
    u16 value;

    vars = VARS(Vars_Set16Init, e);
    e->drawFlags.sortPriority = 1;
    e->groundFxOffsetY = 0;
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

    if (gameState.stageNo >= 5) {
        info = (const u8 *)bgmIndexTable[gameState.stageNo][gameState.floorNo].frame;
        table = set16VgroupTable;
        e->spriteSettings.basePalette = table[info[1] * 2 + 1];
        e->spriteSettings.palette = e->spriteSettings.basePalette;
        GetVGroup(e, table[info[1] * 2]);
    } else {
        info = (const u8 *)&gameState;
        table = set16VgroupIds;
        e->spriteSettings.basePalette = table[gameState.stageNo * 2 + 1];
        e->spriteSettings.palette = e->spriteSettings.basePalette;
        GetVGroup(e, table[info[1] * 2]);
    }
    ido_getNextInfo(e);
    InitAnimationForceUpdate(e, e->type);
}

typedef struct Vars_Set16_2 {
    /* 00 */ u8 unk_00[0x60];
    /* 60 */ u32 requestBits; // request bits from the parent; cleared when the actor acts
} Vars_Set16_2;

// Waits for the type bits, then appears (with smoke unless objId is 0x73).
void set16_wait(Entity *e) {
    u32 bits;
    u8 objIdValue;
    bits = VARS(Vars_Set16_2, e)->requestBits;
    if (bits != (bits & em12_typeMasks[e->areaIndex])) {
        return;
    }
    VARS(Vars_Set16_2, e)->requestBits = 0;
    e->spriteSettings.draw = 1;
    e->action = e->action + 1;
    objIdValue = e->objId;
    if (objIdValue != 0x73) {
        KemuriSet(e);
    }
}

// Handles the riders, then runs the movement handler of the current subaction.
void set16_move(Entity *e) {
    u32 request;
    u8 *player;

    if (e->type < 9) {
        CheckPlayersOnFloor(e);
    } else {
        CheckSmallPlayersOnFloor(e);
        request = VARS(Vars_Set16_2, e)->requestBits;
        player = Knife_Single_SinglePlay_GetInstance();
        player[0xd] = player[0xd] | (u8)request;
    }
    set16_subActionTable[e->subAction](e);
    VARS(Vars_Set16_2, e)->requestBits = 0;
}
