#include "engine/functions.h"
#include "global.h"
#include "engine/misc.h"
#include "engine/effect_state.h"
#include "actor/object/door_silver.h"
#include "actor/object/zeldafade.h"
#include "actor/object/key.h"

// Silver door actor of the door select screen (module door_silver), in set object 0x31. The closed doors are placed
// from key_initTable (x, y and frame per type), which key.cpp also uses.

extern const u8 door_silver_positions[]; // (x, y) pairs indexed by type2
extern EntityFunc set31TypeTable[];
extern EntityFunc doorSilverTable[];

// Set object 0x31, the objects of the door select screen: runs the handler of e->type (silver doors, cursor, keys,
// lever, button prompts).
void Set31(Entity *e) {
    set31TypeTable[e->type](e);
}

// Runs the handler of the silver door's current action.
void door_silver(Entity *e) {
    doorSilverTable[e->action](e);
}

// door_silver_init (0x020692a8): advances the action, sets the sprite priority bits and places the door from the
// per-type position table.
void door_silver_init(Entity *e) {
    e->action++;
    e->spriteSettings.oamPriority = 2;
    e->spriteSettings.drawList = 2;
    e->spriteSettings.draw = 2;
    s16 *row = &key_initTable[e->type * 3];
    e->x.HALF.HI = row[0];
    e->y.HALF.HI = row[1];
    e->frameIndex = row[2];
}

// Once effectState.progress is 3 or more and this door is the selected one, makes it translucent, starts a 16-frame
// fade out and plays sound 0x7f.
void door_silver_wait(Entity *e) {
    if (effectState.progress < 3) {
        return;
    }
    if (effectState.selection != e->type2) {
        return;
    }
    e->action++;
    *(u32 *)&e->spriteSettings = (*(u32 *)&e->spriteSettings & ~0xc00) | 0x400;
    displayState.blendCnt = 0x3f40;
    displayState.blendAlpha = 0x10;
    e->timer = 0x10;
    SoundReq(0x7f);
}

// door_silver_vanish, 0x02069378. Fades the display for the 16 frames of the timer; when it ends the door hides, moves
// to the position given by type2 and the effect state is set to 4.
void door_silver_vanish(Entity *e) {
    displayState.blendAlpha = e->timer | ((0x10 - e->timer) << 8);
    e->timer--;
    if (e->timer != 0) {
        return;
    }
    e->action++;
    *(u32 *)&e->spriteSettings &= ~0xc00;
    e->spriteSettings.draw = 0;
    e->x.HALF.HI = door_silver_positions[e->type2 * 2];
    e->y.HALF.HI = door_silver_positions[e->type2 * 2 + 1];
    effectState.progress = 4;
}

// door_silver_fade, 0x020693fc: when the door-silver flag reaches 5, start the fade and count it up.
void door_silver_fade(Entity *e) {
    if (effectState.progress != 5) {
        return;
    }
    ZeldaFadeSet(e, 0);
    effectState.progress++;
}
