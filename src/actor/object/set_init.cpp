#include "engine/functions.h"
#include "engine/player.h"
#include "global.h"
#include "actor/object/set_init.h"

// Actor set-up (SetInit): gives a new actor the graphics, palette and sprite of its entry in the setup tables.

// Applies the setup table entry of the actor's id (and type, for ids with a sub-table) once: graphics, palette and
// sprite, with other palettes for a few actors in themes 2 and 3.
void SetInit(Entity *e) {
    const u16 *rec;
    u16 colorInfo;

    if (e->flags & 1) {
        return;
    }
    rec = &setInitTable[e->objId * 3];
    if (rec[0] == 0xfffe) {
        return;
    }
    if (rec[0] == 0xffff) {
        rec = setInitSubTables[rec[1]] + e->type * 3;
    }
    if (rec[0] != 0) {
        if (rec[0] & 0x8000) {
            e->tileLo = rec[0];
            e->spriteSettings.tileHi = (u8)((rec[0] & 0x300) >> 8);
        } else {
            GetVGroup(e, rec[0]);
        }
    }
    colorInfo = rec[1];
    if (colorInfo & 0x8000) {
        if (colorInfo != 0x80ff) {
            e->spriteSettings.basePalette = colorInfo;
            e->spriteSettings.palette = e->spriteSettings.basePalette;
        }
        if (gameState.themeNo == 2) {
            if (e->objId == 0 || e->objId == 0xb) {
                switch (e->type) {
                case 1:
                case 6:
                    e->spriteSettings.basePalette = 4;
                    e->spriteSettings.palette = e->spriteSettings.basePalette;
                    break;
                case 2:
                case 8:
                    e->spriteSettings.basePalette = 3;
                    e->spriteSettings.palette = e->spriteSettings.basePalette;
                    break;
                case 3:
                case 9:
                    e->spriteSettings.basePalette = 2;
                    e->spriteSettings.palette = e->spriteSettings.basePalette;
                    break;
                case 10:
                    e->spriteSettings.basePalette = 2;
                    e->spriteSettings.palette = e->spriteSettings.basePalette;
                    break;
                case 11:
                    e->spriteSettings.basePalette = 3;
                    e->spriteSettings.palette = e->spriteSettings.basePalette;
                    break;
                case 12:
                    e->spriteSettings.basePalette = 4;
                    e->spriteSettings.palette = e->spriteSettings.basePalette;
                    break;
                }
            }
        } else if (gameState.themeNo == 3 && e->objId == 1 && e->tileLo != 0x60 && (e->type == 3 || e->type == 0x17)) {
            e->spriteSettings.basePalette = 5;
            e->spriteSettings.palette = e->spriteSettings.basePalette;
        }
    } else {
        e->spriteSettings.basePalette = GetObjColor(colorInfo);
        e->spriteSettings.palette = e->spriteSettings.basePalette;
    }
    e->spriteIndex = rec[2];
    e->flags = 1;
    e->animIndex = 0;
    e->hurtType = 0x38;
    UpdateSpriteForCollisionLayer(e);
}
