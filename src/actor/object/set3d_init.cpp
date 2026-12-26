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
    e->spriteSettings.b0 = 1;
    e->spriteSettings.b30 = 1;
    if (e->type == 0) {
        e->type2 = EmGetAimPl()->type;
        e->direction = CalculateDirectionToEntity(e, playerWork[e->type2].entity);
        v->timer64 = 0x78;
        e->unk_21 = 0;
        e->spriteSettings.b14 = 0;
        e->unk_2e = 4;
        e->speed = 0xaa;
        e->poseId = 1;
        e->unk_40 = 0x3f;
        e->statusFlags = 0xd9;
        e->hitbox = data_02115864;
        SoundReq(0x5f);
        v->unk_74 = 0;
        v->unk_75 = 0;
    } else {
        e->unk_21 = 1;
        e->spriteSettings.b14 = 1;
        e->action++;
    }
}
