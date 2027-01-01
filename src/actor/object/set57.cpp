#include "engine/functions.h"
#include "global.h"
#include "engine/player.h"
#include "actor/object/set57.h"

// Set actor 0x57: an animated object on one map cell that leaves an item when the cell changes.

void set57_init(Entity *e);
void set57_move(Entity *e);

static const EntityFunc set57_actions[] = {set57_init, set57_move}; // indexed by e->action
static const u8 set57_paletteIndex[] = {2, 1, 0}; // indexed by e->type
static const u16 set57_tileIds[] = {0x4013, 0x4014, 0x4015}; // indexed by e->type
static const u8 set57_itemIds[] = {1, 2, 3}; // indexed by e->type

// Set object 0x57: runs the handler of the current action.
void Set57(Entity *e) {
    set57_actions[e->action](e);
}

// set57_init (0x020731f0): sets the palette from set57_paletteIndex; in game mode 2 the object is nudged by (4, -2)
// and shown. Registers the BG cell under it (idx from the grid position) with the tile id of its type.
void set57_init(Entity *e) {
    u16 *base;
    u16 index;
    e->action = 1;
    e->drawFlags.sortPriority = 0;
    e->spriteSettings.palette = set57_paletteIndex[e->type];
    if (gameState.stageNo == 2) {
        e->spriteSettings.draw = 1;
        e->x.HALF.HI += 4;
        e->y.HALF.HI -= 2;
    }
    InitAnimationForceUpdate(e, 0);
    e->frameDuration = (Random() & 0xf0) + 1;
    base = (u16 *)GetBgBuffAdrs(e->layer);
    index = ((e->x.HALF.HI - mapState.originX) >> 4) | (((e->y.HALF.HI - mapState.originY) >> 4) << 6);
    V57(e)->cellPtr = base + 2 + index;
    V57(e)->tileIndex = set57_tileIds[e->type];
    SetTileIndex(V57(e)->tileIndex, index, e->layer);
}

// Animates with random pauses while the cell keeps the saved tile; once it changes, drops the item of its type and
// removes itself.
void set57_move(Entity *e) {
    if (V57(e)->tileIndex == *V57(e)->cellPtr) {
        UpdateAnimationSingleFrame(e);
        if ((e->frame & 0x80) == 0) {
            return;
        }
        InitAnimationForceUpdate(e, 0);
        e->frameDuration = (Random() & 0xf0) + 1;
        return;
    }
    {
        Entity *item = ItemSet(e, set57_itemIds[e->type]);
        if (item != NULL) {
            item->type2 = 4;
            item->y.HALF.HI += 8;
            item->z.HALF.HI -= 8;
            item->direction = 0x90;
        }
    }
    PutObjWork(e);
}
