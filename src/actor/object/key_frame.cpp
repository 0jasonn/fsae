#include "engine/functions.h"
#include "global.h"
#include "engine/player.h"
#include "actor/object/ss.h"
#include "actor/object/key_3.h"

// Key actor (module key_frame), 0x0206e054 .. 0x0206e2c8.
// Address -> name: 0x0206e054 key_frame, 0x0206e11c key_child, 0x0206e1b8 key_child_set, 0x0206e210 key_type_set

// Byte tables indexed by KnifeApp cursor index (cb0), each data_ name in the ROM
extern const u8 keyFrameBaseTable[];   // keyFrameBaseTable
extern const u8 keyTypeMaskTable[];    // keyTypeMaskTable
extern const u8 keyTypeShiftTable[];   // keyTypeShiftTable
extern const u8 keyTypeFrameIndexTable[];   // keyTypeFrameIndexTable
extern const u8 keyTypeBankTable[];    // keyTypeBankTable, indexed by bank value or cb0 + 4
extern u8 keyTypeFlags[];              // keyTypeFlags, rows of 8 indexed by type2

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
extern u8 keyTypeFlags[];

typedef struct KeyPlayerState {
    u8 playerCount;
} KeyPlayerState;

void key_type_set(Entity *e) {
    u8 flags;

    u8 m = keyTypeMaskTable[KNIFE_CURSOR_INDEX()]; u8 k = keyTypeFlags[e->type2 * 8]; flags = k & m;
    if (flags == 0) {
        e->spriteSettings.draw = 0;
        return;
    }
    flags >>= keyTypeShiftTable[KNIFE_CURSOR_INDEX()];
    e->frameIndex = keyTypeFrameIndexTable[KNIFE_CURSOR_INDEX()];
    e->spriteSettings.palette = (flags != 3) ? keyTypeBankTable[flags] : keyTypeBankTable[KNIFE_CURSOR_INDEX() + 4];
}
