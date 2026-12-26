#include "engine/functions.h"
#include "ui/stagesel_common.h"

// tama0c_init, 0x0207cdb4. Advances the action and sets the sprite level, timer, drop height, hitbox and layer.
void tama0c_init(Entity *e) {
    e->action++;
    e->timer = 0x1e;
    e->spriteSettings.palette++;
    e->spriteSettings.basePalette = e->spriteSettings.palette;
    e->spriteSettings.draw = 1;
    e->groundFxOffsetY = 4;
    e->z.HALF.HI = -0x3c;
    e->hitbox = tama0c_hitbox;
    e->layer = 0x4000;
    e->tileLo = 0x80;
    InitAnimationForceUpdate(e, 7);
}
