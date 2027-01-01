#include "engine/functions.h"
#include "actor/object/parasw_2.h"
#include "global.h"

// Switch sequence actor (module parasw), types of set object 0x1b: groups of area flag bits have to be set group after
// group, each within 0x14 frames, else it starts over. parasw_00 uses 5 groups of 3 bits, parasw_01 4 groups of 3 and
// parasw_02 5 groups of 2.

void ps00_init(Entity *e);
void ps00_start(Entity *e);
void ps00_wait(Entity *e);
void ps00_check(Entity *e);
void ps00_end(Entity *e);
void ps02_init(Entity *e);
void ps02_start(Entity *e);
void ps02_wait(Entity *e);
void ps02_check(Entity *e);
void ps02_end(Entity *e);
void ps01_end(Entity *e);

// Indexed by e->action
static EntityFunc parasw00_actions[] = {
    ps00_init, ps00_start, ps00_wait, ps00_check, ps00_wait, ps00_check, ps00_wait, ps00_check, ps00_wait, ps00_end,
};
static EntityFunc parasw02_actions[] = {
    ps02_init, ps02_start, ps02_wait, ps02_check, ps02_wait, ps02_check, ps02_wait, ps02_check, ps02_wait, ps02_end,
};
static EntityFunc parasw01_actions[] = {
    ps00_init, ps00_start, ps00_wait, ps00_check, ps00_wait, ps00_check, ps00_wait, ps01_end,
};

// Runs the handler of the current action (5 groups of 3 bits).
void parasw_00(Entity *e) {
    parasw00_actions[e->action](e);
}

// Sets a delay of 0x14 frames and the first bit of the second group.
void ps00_init(Entity *e) {
    e->timer = 0x14;
    e->subtimer = 3;
    e->action++;
}

// After the delay waits until all bits of the first group (0 to 2) are set.
void ps00_start(Entity *e) {
    if (e->timer != 0) {
        e->timer--;
        return;
    }
    if (check_flag(em12_typeMasks[e->areaIndex], 0, 3)) {
        e->action++;
    }
}

// Waits for any bit of the next group and then starts the 0x14 frame limit; also used by parasw_01.
void ps00_wait(Entity *e) {
    if (check_next(em12_typeMasks[e->areaIndex], e->subtimer, 3)) {
        e->timer = 0x14;
        e->action++;
    }
}

// All bits of the group in time: goes on to the next group (sound 8). Time over: starts again (sound 0x40).
void ps00_check(Entity *e) {
    e->timer--;
    if (e->timer == 0) {
        e->action = 0;
        SoundReq(0x40);
        return;
    }
    if (!check_flag(em12_typeMasks[e->areaIndex], e->subtimer, 3)) {
        return;
    }
    e->action++;
    e->subtimer += 3;
    SoundReq(8);
}

// Last group (bits 12 to 14): when it is complete in time, sets flag bit 15 and removes itself.
void ps00_end(Entity *e) {
    e->timer--;
    if (e->timer == 0) {
        e->action = 0;
        SoundReq(0x40);
        return;
    }
    if (!check_flag(em12_typeMasks[e->areaIndex], 0xc, 3)) {
        return;
    }
    em12_typeMasks[e->areaIndex] |= 0x8000;
    SoundReq(0x10);
    PutObjWork(e);
}

// Runs the handler of the current action (4 groups of 3 bits).
void parasw_01(Entity *e) {
    parasw01_actions[e->action](e);
}

// Last group (bits 9 to 11): when it is complete in time, sets flag bit 12 and removes itself.
void ps01_end(Entity *e) {
    e->timer--;
    if (e->timer == 0) {
        e->action = 0;
        SoundReq(0x40);
        return;
    }
    if (!check_flag(em12_typeMasks[e->areaIndex], 9, 3)) {
        return;
    }
    em12_typeMasks[e->areaIndex] |= 0x1000;
    SoundReq(0x10);
    PutObjWork(e);
}

// Runs the handler of the current action (5 groups of 2 bits).
void parasw_02(Entity *e) {
    parasw02_actions[e->action](e);
}

// Sets a delay of 0x14 frames and the first bit of the second group.
void ps02_init(Entity *e) {
    e->timer = 0x14;
    e->subtimer = 2;
    e->action++;
}

// After the delay waits until both bits of the first group are set.
void ps02_start(Entity *e) {
    if (e->timer != 0) {
        e->timer--;
        return;
    }
    if (check_flag(em12_typeMasks[e->areaIndex], 0, 2)) {
        e->action++;
    }
}

// Waits for a bit of the next group and then starts the 0x14 frame limit.
void ps02_wait(Entity *e) {
    if (check_next(em12_typeMasks[e->areaIndex], e->subtimer, 2)) {
        e->timer = 0x14;
        e->action++;
    }
}

// Both bits in time: goes on to the next group (sound 8). Time over: starts again (sound 0x40).
void ps02_check(Entity *e) {
    e->timer--;
    if (e->timer == 0) {
        e->action = 0;
        SoundReq(0x40);
        return;
    }
    if (!check_flag(em12_typeMasks[e->areaIndex], e->subtimer, 2)) {
        return;
    }
    e->action++;
    e->subtimer += 2;
    SoundReq(8);
}

// Last group (bits 8 and 9): when it is complete in time, sets flag bit 10 and removes itself.
void ps02_end(Entity *e) {
    e->timer--;
    if (e->timer == 0) {
        e->action = 0;
        SoundReq(0x40);
        return;
    }
    if (!check_flag(em12_typeMasks[e->areaIndex], 8, 2)) {
        return;
    }
    em12_typeMasks[e->areaIndex] |= 0x400;
    SoundReq(0x10);
    PutObjWork(e);
}
