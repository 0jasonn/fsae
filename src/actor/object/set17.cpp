#include "engine/functions.h"
#include "global.h"
#include "actor/object/setcommon.h"

// Short flame object (module set17), set object 0x17: hits and lights torches for the length of its animation.

extern const EntityFunc set17_stateTable[]; // indexed by e->action (was set17_stateTable)
extern const u8 set17_hitbox[];             // was set17_hitbox

// Runs the handler of the current action.
void set17_run(Entity *e) {
    set17_stateTable[e->action](e);
}

extern const u8 set17_hitbox[]; // 0x02115abc

// Sets up the hitbox, starts animation 7 and plays a sound.
void set17_init(Entity *e) {
    u32 spriteWord;
    u8 nextAction;
    spriteWord = *(u32 *)&e->spriteSettings;
    spriteWord = (spriteWord & ~0x3) | 1;
    *(u32 *)&e->spriteSettings = spriteWord;
    e->groundFxOffsetY = 0;
    nextAction = e->action + 1;
    e->action = nextAction;
    e->statusFlags = 0x8c;
    e->hurtType = 0x36;
    e->hitbox = set17_hitbox;
    e->collisionMask = 0x200;
    AddCheckSlot(e);
    InitAnimationForceUpdate(e, 7);
    SoundReq(0x1d);
}

// Lights torches while animating; removed at the end of the animation.
void set17_move(Entity *e) {
    UpdateAnimationSingleFrame(e);
    if (e->frame == 0) {
        return;
    }
    if (e->frame & 0x80) {
        RemoveCheckSlot(e);
        PutObjWork(e);
        return;
    }
    TaimatuIgnition(e, 5);
}
