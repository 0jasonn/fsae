#include "engine/functions.h"
#include "game/zmem.h"
#include "engine/player.h"
#include "global.h"
#include "actor/object/sword_move.h"

extern const s8 data_020dc70a[];
extern const s8 data_020dc77c[];

void sword_plsync(Entity *e, Entity *other) {
    u16 idx;
    e->unk_21 = other->unk_21 - 0x25;
    if (playerWork[e->type].actionFlags & 0x40) {
        e->spriteSettings.flipX = 0;
    } else if (other->animationState & 2) {
        e->spriteSettings.flipX = other->spriteSettings.flipX ^ 1;
    } else {
        e->spriteSettings.flipX = other->spriteSettings.flipX;
    }
    if (e->contactFlags & 0x80) {
        if (other->iframes == 0 || other->iframes == 0x81) {
            if (e->unk_42 == 0 && e->contactedEntity != NULL && e->contactedEntity->objKind == 3 &&
                e->contactedEntity->objId == 0x2d) {
            } else {
                other->iframes = e->iframes;
                other->baseDirection = e->baseDirection;
                other->unk_42 = e->unk_42;
            }
            e->unk_42 = 0;
            e->baseDirection = 0;
            e->iframes = 0;
        }
        if (playerWork[e->type].actionFlags != 0) {
            switch (e->contactFlags & 0x7f) {
            case 0x26:
            case 0xc: {
                Entity *w;
                playerWork[e->type].actionFlags |= 8;
                other->unk_42 = 2;
                w = GetObjWork();
                if (w != NULL) {
                    w->objKind = 6;
                    w->objId = 0xf;
                    w->type = 0x10;
                    w->x.HALF.HI = e->x.HALF.HI + data_020dc70a[e->animationState];
                    w->y.HALF.HI = e->y.HALF.HI + data_020dc70a[e->animationState + 1];
                    w->z.WORD = e->z.WORD;
                    RegistObjWork(6, w);
                }
                if (!(playerWork[e->type].actionFlags & 0x20)) {
                    playerWork[e->type].actionFlags &= 0xfe;
                }
                break;
            }
            case 0x34:
            case 0x3f:
                break;
            default:
                if ((e->contactFlags & 0x7f) == 4) {
                    if (!KnifeApp_isWirelessMode(KnifeApp_getInstance())) {
                        if (Knife_Single_SinglePlay_GetInstance()[1] != 0) {
                            break;
                        }
                    }
                }
                if (!(playerWork[e->type].actionFlags & 0xc0)) {
                    playerWork[e->type].actionFlags = 0;
                    playerWork[e->type].inUse = 0;
                    playerWork[e->type].weapon = NULL;
                    func_020841b0(e);
                    zFree((void *)e->hitbox);
                    PutObjWork(e);
                }
                break;
            }
        }
    }
    if (e->iframes != 0) {
        if ((s8)e->iframes > 0) {
            e->iframes--;
        } else {
            e->iframes++;
        }
    }
    idx = (other->unk_21 - 0x25) << 2;
    ((s8 *)e->hitbox)[0] = data_020dc77c[idx];
    ((s8 *)e->hitbox)[1] = data_020dc77c[idx + 1];
    ((s8 *)e->hitbox)[6] = data_020dc77c[idx + 2];
    ((s8 *)e->hitbox)[7] = data_020dc77c[idx + 3];
    if (e->spriteSettings.flipX) {
        ((s8 *)e->hitbox)[0] = -((s8 *)e->hitbox)[0];
    }
}
