#include "engine/functions.h"
#include "engine/player.h"
#include "global.h"
#include "actor/object/set3d.h"

// set3d_init, 0x0205cfac: shows the actor and starts rising. Type 0 picks the player nearest in aim, faces it and
// becomes the hunting body (stats, hitbox, sound); other types only switch their layer bits and skip ahead.
void set3d_init(Entity *e) {
    Vars_Set3d *v = VARS(Vars_Set3d, e);
    e->action++;
    e->zVelocity = 0x4000;
    e->spriteSettings.draw = 1;
    e->spriteSettings.oamPriority = 1;
    if (e->type == 0) {
        e->type2 = EmGetAimPl()->type;
        e->direction = CalculateDirectionToEntity(e, playerWork[e->type2].entity);
        v->timer64 = 0x78;
        e->frameIndex = 0;
        e->spriteSettings.drawList = 0;
        e->groundFxOffsetY = 4;
        e->speed = 0xaa;
        e->hitType = 1;
        e->hurtType = 0x3f;
        e->statusFlags = 0xd9;
        e->hitbox = set3d_hitbox;
        SoundReq(0x5f);
        v->rupeeDropCount = 0;
        v->shortDropCount = 0;
    } else {
        e->frameIndex = 1;
        e->spriteSettings.drawList = 1;
        e->action++;
    }
}
