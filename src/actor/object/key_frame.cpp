#include "engine/functions.h"
#include "global.h"
#include "engine/player.h"
#include "actor/object/ss.h"
#include "actor/object/key_3.h"

// Keys of the stage select screen (module key_frame): the frame beside the parent object and one key mark per player in
// it.

// Byte tables indexed by KnifeApp cursor index (cb0), each data_ name in the ROM
extern const u8 keyFrameBaseTable[];   // keyFrameBaseTable
extern const u8 keyTypeMaskTable[];    // keyTypeMaskTable
extern const u8 keyTypeShiftTable[];   // keyTypeShiftTable
extern const u8 keyTypeFrameIndexTable[];   // keyTypeFrameIndexTable
extern const u8 keyTypeBankTable[];    // keyTypeBankTable, indexed by bank value or cb0 + 4

// On the first frame creates the key marks. Then follows its parent with the picture for the selected stage and the
// player count; off screen for stage select entries 4 and 5.
void key_frame(Entity *e) {
    u8 action = e->action;

    switch (action) {
    case 0:
        e->action = action + 1;
        e->drawFlags.sortPriority = 0;
        e->spriteSettings.drawList = 1;
        e->spriteSettings.oamPriority = 1;
        key_child_set(e);
        /* fall through */
    case 1:
        break;
    default:
        return;
    }
    e->frameIndex = gameState.playerCount + keyFrameBaseTable[KNIFE_CURSOR_INDEX()] - 2;
    e->x.HALF.HI = e->parent->x.HALF.HI + 0x1c;
    e->y.HALF.HI = e->parent->y.HALF.HI - 8;
    if (KNIFE_CURSOR_INDEX() == 4 || KNIFE_CURSOR_INDEX() == 5) {
        e->y.HALF.HI = 0xff;
        e->x.HALF.HI = 0xff;
    }
}

// Key mark of player type2: follows the frame (parent) and shows that player's mark for the selected stage.
void key_child(Entity *e) {
    u8 action = e->action;

    switch (action) {
    case 0:
        e->action = action + 1;
        e->spriteSettings.drawList = 1;
        e->drawFlags.sortPriority = 1;
        e->spriteSettings.oamPriority = 1;
        /* fall through */
    case 1:
        break;
    default:
        return;
    }
    e->spriteSettings.draw = e->parent->spriteSettings.draw;
    e->x.HALF.HI = e->parent->x.HALF.HI + 0xa + e->type2 * 0xb;
    e->y.HALF.HI = e->parent->y.HALF.HI + 0x10;
    key_type_set(e);
}

// Creates one key mark (set object 0x46 type 0x15) for each player and makes e its parent.
void key_child_set(Entity *e) {
    u8 i;

    for (i = 0; i < gameState.playerCount; i++) {
        Entity *child = GetSetWork(0x46, 0x15, i);
        if (child != NULL) {
            child->parent = e;
        }
    }
}

extern const u8 keyTypeMaskTable[];
extern const u8 keyTypeShiftTable[];
extern const u8 keyTypeFrameIndexTable[];
extern const u8 keyTypeBankTable[];

// Reads the bits of player type2 for the selected stage (fieldBits) and picks the picture and palette; hidden when none
// is set.
void key_type_set(Entity *e) {
    u8 flags;

    u8 m = keyTypeMaskTable[KNIFE_CURSOR_INDEX()]; u8 k = gameState.slots[e->type2].fieldBits; flags = k & m;
    if (flags == 0) {
        e->spriteSettings.draw = 0;
        return;
    }
    flags >>= keyTypeShiftTable[KNIFE_CURSOR_INDEX()];
    e->frameIndex = keyTypeFrameIndexTable[KNIFE_CURSOR_INDEX()];
    e->spriteSettings.palette = (flags != 3) ? keyTypeBankTable[flags] : keyTypeBankTable[KNIFE_CURSOR_INDEX() + 4];
}
