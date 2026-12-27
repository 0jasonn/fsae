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

extern const EntityFunc set16_stateTable[]; // indexed by e->action (was set16_stateTable)

typedef struct Vars_Set16 {
    /* 00 */ u8 unk_00[0x70];
    /* 70 */ s32 counter; // frames left before the actor is removed
} Vars_Set16;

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

extern const EntityFunc set16_subActionTable[]; // indexed by e->subAction (was set16_subActionTable)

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
