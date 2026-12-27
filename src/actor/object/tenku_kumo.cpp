#include "engine/functions.h"
#include "global.h"
#include "actor/object/tenku_kumo.h"

// Actor tenku_kumo: the clouds of a sky scene (tenku: sky, kumo: cloud).

// Runs the handler of the current action.
void tenku_kumo(Entity *e) {
    tenkuKumoTable[e->action](e);
}

// Sets up a translucent (type 4: opaque) cloud of its type, shifted by the scroll offset.
void tenku_kumo_init(Entity *e) {
    int nextAction = e->action + 1;
    u32 settings = *(u32 *)&e->spriteSettings;

    settings = (settings & ~3) | 1;
    settings = (settings & ~0xc000) | 0x8000;
    settings = (settings & ~0xc0000000) | 0x80000000;
    settings = (settings & ~0xf0000) | 0x50000;
    *(u32 *)&e->spriteSettings = settings;
    if (e->type != 4) {
        *(u32 *)&e->spriteSettings = (settings & ~0xc00) | 0x400;
    }
    e->action = nextAction;
    set_pos(e);
    e->x.HALF.HI += effectState.tenkuScroll;
    InitAnimationForceUpdate(e, e->type);
}

// Follows the scroll offset; the cloud turns opaque while a zelda fade is not finished.
void tenku_kumo_move(Entity *e) {
    set_pos(e);
    e->x.HALF.HI += effectState.tenkuScroll;
    if (ZeldaFadeFlagGet() == 0) {
        *(u32 *)&e->spriteSettings &= ~0xc00;
    }
}
