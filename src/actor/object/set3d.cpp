#include "engine/functions.h"
#include "global.h"
#include "actor/object/set3d.h"

// Set3d actor (module set3d). Address -> name:
//   0x0205ceec Set3d (original name)
//   (set3d_init at 0x0205cfac is in scratch/agentF/nonmatching; set3dyure at 0x0205d940 is too)

extern const EntityFunc data_020d8c24[]; // state table indexed by e->action

void Set3d(Entity *e) {
    u32 drawList;
    u32 oamPriority;

    data_020d8c24[e->action](e);
    if (e->type == 0) {
        drawList = e->spriteSettings.drawList;
        oamPriority = e->spriteSettings.oamPriority;
        ResolveCollisionLayer(e);
        e->spriteSettings.drawList = drawList;
        e->spriteSettings.oamPriority = oamPriority;
    }
    if (e->type != 0) {
        return;
    }
    if (e->action == 1 || e->action == 5) {
        return;
    }
    set3dyure(e);
    if (VARS(Vars_Set3d, e)->waitCount-- == 0) {
        SoundReq(0x4c);
        e->timer = 0x40;
        e->action = 5;
        e->spriteSettings.draw = 1;
    }
}
