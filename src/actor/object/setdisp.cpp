#include "engine/functions.h"
#include "global.h"
#include "actor/object/setdisp.h"

// EffectSet (0x02076a20): spawns a child work of kind 0xf and links it to e as its parent. Returns the child, or NULL.
Entity *EffectSet(Entity *e, int kind, int arg) {
    Entity *child;

    child = GetSetWork(0xf, kind, arg);
    if (child != NULL) {
        ObjPosCopy(e, child);
        child->parent = e;
    }
    return child;
}

// SetDisp (0x02076a50): spawns a display work (kind 0x60) placed at e, copying its timer, layer and sprite settings.
Entity *SetDisp(Entity *e, u8 a, u8 b, u8 c) {
    Entity *child;

    child = GetSetWork(0x60, a, b);
    if (child == NULL) {
        return NULL;
    }
    ObjPosCopy(e, child);
    child->timer = c;
    child->spriteIndex = e->spriteIndex;
    child->spriteSettings.basePalette = e->spriteSettings.palette;
    child->spriteSettings.palette = child->spriteSettings.basePalette;
    child->spriteSettings.drawList = e->spriteSettings.drawList;
    child->spriteSettings.oamPriority = e->spriteSettings.oamPriority;
    child->spriteSettings.tileHi = e->spriteSettings.tileHi;
    child->tileLo = e->tileLo;
    child->drawFlags.sortPriority = 0;
    return child;
}
