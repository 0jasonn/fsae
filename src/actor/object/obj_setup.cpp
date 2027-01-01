#include "engine/functions.h"
#include "engine/player.h"
#include "actor/object/putobj.h"
#include "actor/object/tama_main.h"
#include "global.h"

typedef int (*GetVGroupResultFunc)(Entity *, u16);

// Main function of each tama object
extern const EntityFunc tamaMainTable[] = {
    Tama00, Tama01, Tama02, Tama03, Tama04, Tama05,
    Tama06, Tama07, Tama08, Tama09, Tama0a, Tama0b,
    Tama0c, Tama0d, Tama0e, tama0f_contact, tama10_dispatch, Tama11,
};

// TamaInit (0x0207c648): object setup from the tamaInitTable record table; returns 1 when the graphics group
// could not be taken
// The name TamaInit is provisional.
extern "C" int TamaInit(Entity *e) {
    const u16 *rec;

    if (e->flags & 1) {
        return 0;
    }
    rec = tamaInitTable + e->objId * 8;
    if (rec[0] == 0xffff) {
        rec = tamaInitSubTables[rec[1]] + e->type * 8;
    }
    if (rec[0] != 0) {
        if (rec[0] & 0x8000) {
            e->tileLo = (u8)rec[0];
            {
                u8 bits = (rec[0] & 0x300) >> 8;
                e->spriteSettings.tileHi = bits;
            }
        } else {
            if (((GetVGroupResultFunc)GetVGroup)(e, rec[0])) {
                return 1;
            }
        }
    }
    if (rec[1] & 0x8000) {
        e->spriteSettings.basePalette = rec[1];
        e->spriteSettings.palette = e->spriteSettings.basePalette;
    } else {
        e->spriteSettings.basePalette = GetObjColor(rec[1] & 0xff);
        e->spriteSettings.palette = e->spriteSettings.basePalette;
    }
    e->flags = 1;
    e->spriteIndex = (u8)rec[2];
    {
        u8 statusBits = (rec[3] & 0x8000) >> 8;
        e->statusFlags = statusBits | 9;
    }
    e->hurtType = (u8)rec[3];
    e->attackKnockback = (rec[3] & 0x7f00) >> 8;
    e->attackDamage = (rec[4] & 0xff00) >> 8;
    if (e->health == 0x20) {
        rec += 5;
    } else {
        e->health = (u8)rec[4];
        rec += 5;
    }
    e->speed = rec[0];
    e->hitType = (u8)rec[1];
    e->collisionMask = rec[2];
    e->animIndex = 0;
    UpdateSpriteForCollisionLayer(e);
    return 0;
}
