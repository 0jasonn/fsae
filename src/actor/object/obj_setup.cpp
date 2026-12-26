#include "engine/functions.h"
#include "engine/player.h"
#include "actor/object/putobj.h"
#include "global.h"

typedef int (*GetVGroupResultFunc)(Entity *, u16);

// func_0207c648 (0x0207c648): object setup from the data_020dd0d0 record table; returns 1 when the graphics group
// could not be taken
extern "C" int func_0207c648(Entity *e) {
    const u16 *rec;

    if (e->unk_19 & 1) {
        return 0;
    }
    rec = data_020dd0d0 + e->objId * 8;
    if (rec[0] == 0xffff) {
        rec = data_020dd068[rec[1]] + e->type * 8;
    }
    if (rec[0] != 0) {
        if (rec[0] & 0x8000) {
            e->unk_20 = (u8)rec[0];
            {
                u8 bits = (rec[0] & 0x300) >> 8;
                e->spriteSettings.b6 = bits;
            }
        } else {
            if (((GetVGroupResultFunc)GetVGroup)(e, rec[0])) {
                return 1;
            }
        }
    }
    if (rec[1] & 0x8000) {
        e->spriteSettings.b20 = rec[1];
        e->spriteSettings.b16 = e->spriteSettings.b20;
    } else {
        e->spriteSettings.b20 = GetObjColor(rec[1] & 0xff);
        e->spriteSettings.b16 = e->spriteSettings.b20;
    }
    e->unk_19 = 1;
    e->unk_1b = (u8)rec[2];
    {
        u8 statusBits = (rec[3] & 0x8000) >> 8;
        e->statusFlags = statusBits | 9;
    }
    e->unk_40 = (u8)rec[3];
    e->attackKnockback = (rec[3] & 0x7f00) >> 8;
    e->attackDamage = (rec[4] & 0xff00) >> 8;
    if (e->health == 0x20) {
        rec += 5;
    } else {
        e->health = (u8)rec[4];
        rec += 5;
    }
    e->speed = rec[0];
    e->poseId = (u8)rec[1];
    e->unk_5c = rec[2];
    e->unk_23 = 0;
    UpdateSpriteForCollisionLayer(e);
    return 0;
}
