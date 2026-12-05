#include "engine/functions.h"
#include "ui/stagesel_common.h"

// tama0c_init, 0x0207cdb4. Advances the action and sets the sprite level, timer, drop height, hitbox and layer.
void tama0c_init(Entity *e) {
    e->action++;
    e->timer = 0x1e;
    e->spriteSettings.b16++;
    e->spriteSettings.b20 = e->spriteSettings.b16;
    e->spriteSettings.b0 = 1;
    e->unk_2e = 4;
    e->z.HALF.HI = -0x3c;
    e->hitbox = data_020dcab4;
    e->layer = 0x4000;
    e->unk_20 = 0x80;
    InitAnimationForceUpdate(e, 7);
}
