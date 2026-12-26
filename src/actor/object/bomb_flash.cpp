#include "engine/functions.h"
#include "global.h"
#include "actor/object/bomb_flash.h"

// Bomb actor, fuse flash and wall check (module bomb). Address -> name:
//   0x02024344 bombFlash: pulses the bomb's scale while the fuse is in its last 0x28 frames and blinks its palette.
//   0x02024400 BombWallCk (original name BombWallCk(OBJ_WORK_*))

typedef struct Vars_BombFlash {
    u8 unk_00[0x60];
    u32 flashPhase; // 0x60: pulse phase, moved by 0x10 per frame; bit 15 is the direction
} Vars_BombFlash;

extern KnifeObjAffineSrcData scrollArgs;

void bombFlash(Entity *e) {
    s32 blinkMask;
    s32 scale;

    if (e->subtimer > 0x28) {
        blinkMask = 8;
    } else {
        blinkMask = 4;
        if (VARS(Vars_BombFlash, e)->flashPhase & 0x8000) {
            VARS(Vars_BombFlash, e)->flashPhase -= 0x10;
        } else {
            VARS(Vars_BombFlash, e)->flashPhase += 0x10;
        }
        if ((VARS(Vars_BombFlash, e)->flashPhase & 0xf0) == 0 || (VARS(Vars_BombFlash, e)->flashPhase & 0xf0) > 0x80) {
            VARS(Vars_BombFlash, e)->flashPhase ^= 0x8000;
        }
        scale = 0x130 - (VARS(Vars_BombFlash, e)->flashPhase & 0xf0);
        ((s16 *)scrollArgs.data)[0] = scale;
        ((s16 *)scrollArgs.data)[1] = scale;
        ((s16 *)scrollArgs.data)[2] = 0;
        ObjAffineSet2(&scrollArgs, e);
    }
    if (e->subtimer & blinkMask) {
        e->spriteSettings.palette = e->spriteSettings.basePalette;
    } else {
        e->spriteSettings.palette = 0;
    }
}

// Checks the 3x3 cells around the bomb (offsets of 0x10 in both directions) and, where a cell has kind 0x3c, spawns
// an object of type 0x49 at that cell.
void BombWallCk(Entity *e) {
    s16 y;
    s32 offX;
    s32 offY;
    u8 row;
    u8 col;
    s16 x;
    Entity *child;

    offY = 0x10;
    for (row = 3; row != 0; row--) {
        y = offY;
        offX = 0x10;
        for (col = 3; col != 0; col--) {
            x = offX;
            if (GetActTileRelativeToEntity(e, x, y) == 0x3c) {
                child = GetSetWork(0x49, 0, 0);
                if (child != NULL) {
                    child->x.HALF.HI = e->x.HALF.HI + offX;
                    child->y.HALF.HI = e->y.HALF.HI + offY;
                }
            }
            offX -= 0x10;
        }
        offY -= 0x10;
    }
}
