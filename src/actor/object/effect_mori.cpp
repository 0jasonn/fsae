#include "engine/functions.h"
#include "global.h"
#include "actor/object/effect_mori.h"

// Stage select effect mori (module effect_mori; mori = forest): birds that take off at random times.

// Runs the handler of the current action; removes the object once the stage select cursor leaves type2.
void effect_mori(Entity *e) {
    effectMoriTable[e->action](e);
    if (e->type2 == KNIFE_CURSOR_INDEX()) {
        return;
    }
    PutObjWork(e);
}

// Sets the draw priority, position and animation by type, with a start delay of 8 frames.
void effect_mori_init(Entity *e) {
    u32 settings = *(u32 *)&e->spriteSettings;
    u8 action = e->action;
    int nextAction;

    settings = (settings & ~0xc000) | 0x8000;
    settings &= ~0xc0000000;
    nextAction = action + 1;
    e->action = nextAction;
    *(u32 *)&e->spriteSettings = settings | 0x40000000;
    e->timer = 1;
    e->subtimer = 8;
    set_pos(e);
    InitAnimationForceUpdate(e, e->type);
}

// After the start delay counts timer down, then creates a bird and goes on to the animation (move).
void effect_mori_wait(Entity *e) {
    u8 timer;

    if (e->subtimer == 0) {
        e->spriteSettings.draw = 1;
    } else {
        e->subtimer--;
        return;
    }
    timer = e->timer;
    e->timer = timer - 1;
    if (timer == 0) {
        e->timer = 0x10;
        e->action++;
        birdSet(e);
    }
}

// The spawn table is read through a non-const view here: a const declaration lets mwcc hoist the record loads above
// the stores into the bird.
extern BirdRecord effect_mori_birdRecords[]; // birdRecords

// Spawns one bird from a random record of the table and turns its heading by a random step of -2..+2.
void birdSet(Entity *e) {
    BirdRecord *record = &effect_mori_birdRecords[Random() & 3];
    Entity *bird = GetSetWork(0x46, 0xb, e->type2);

    if (bird == NULL) {
        return;
    }
    bird->x.HALF.HI = record->x;
    bird->y.HALF.HI = record->y;
    bird->direction = record->direction;
    bird->speed = record->speed & 0xff;
    switch (Random() & 0xf) {
    case 0:
        bird->direction += 1;
        break;
    case 1:
        bird->direction -= 1;
        break;
    case 2:
        bird->direction += 2;
        break;
    case 3:
        bird->direction -= 2;
        break;
    }
    bird->direction &= 0x1f;
}

// Animates; after timer frames goes back to the wait with a random new time of 0 to 120 frames.
void effect_mori_move(Entity *e) {
    u8 timer = e->timer;

    e->timer = timer - 1;
    if (timer == 0) {
        e->timer = (Random() & 0xf) << 3;
        e->action--;
    }
    UpdateAnimationSingleFrame(e);
}
