#ifndef ENGINE_DRAW_LIST_H
#define ENGINE_DRAW_LIST_H

#include "engine/entity.h"

// Lists of the objects to draw in this frame (gba/gba_object.s and gba/gba_screen.s).

// Objects in no order. DrawEntity adds an object to the list spriteSettings.drawList, DrawEntities sorts, draws and empties them.
typedef struct DrawList {
    /* 00 */ u8 count;
    /* 01 */ u8 pad_01[3];
    /* 04 */ Entity *entities[160];
} DrawList; // size 0x284
extern DrawList data_0212d888; // list 0, in front of the others
extern DrawList data_0212db0c; // list 1
extern DrawList data_0212d380; // list 2, also the shadows of objects in the air
extern DrawList data_0212d604; // list 3

// The sprite of an object on the screen, all that its shadow needs
typedef struct DrawnSprite {
    /* 00 */ s32 y;
    /* 04 */ u32 attr2;  // priority, palette and the high bits of the tile number
    /* 08 */ s32 x;
    /* 0c */ u32 attr01; // mode, affine and flip bits
} DrawnSprite;
extern u32 data_0212c4ec;           // number of saved sprites
extern DrawnSprite data_0212ee90[]; // saved sprites, Entity.shadowSlot - 1 is the index

#endif
