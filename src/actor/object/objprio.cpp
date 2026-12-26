#include "engine/functions.h"
#include "engine/entity.h"
#include "engine/player.h"
#include "global.h"
#include "actor/object/objprio.h"
#include "actor/object/objprio_2.h"

// Object priority checks (module objprio). Address -> name:
//   0x0204fe54 ObjJumpPrioCheck
//   0x0204ff68 ObjLiftPrioCheck

// ObjJumpPrioCheck (0x0204fe54): sets the sprite priority bits from the map cells around a jumping entity.
// Returns 1 when the cell above is solid (and not the 0x4a2 tile), otherwise 0.
int ObjJumpPrioCheck(Entity *e) {
    if ((e->layer & 0x8000) == 0) {
        int cell = GetCellKindAtWorldCoords(e->x.HALF.HI, (s16)(e->y.HALF.HI - 4), 0x8000);
        if (cell != 0) {
            if (cell != 0x4a2) {
                e->spriteSettings.b30 = 2;
                e->spriteSettings.b14 = e->spriteSettings.b30;
                return 1;
            }
        } else {
            u32 cellBelow = GetCellKindAtWorldCoords(e->x.HALF.HI, (s16)(e->y.HALF.HI + 0x10), 0x4000);
            if (GetActTileForCellKind(cellBelow) == 0x4009 || (cellBelow >= 0x109 && cellBelow <= 0x10c)) {
                e->spriteSettings.b30 = 2;
                e->spriteSettings.b14 = e->spriteSettings.b30;
                return 0;
            } else {
                e->spriteSettings.b30 = 1;
                e->spriteSettings.b14 = e->spriteSettings.b30;
                return 0;
            }
        }
    }
    return 0;
}

// ObjLiftPrioCheck (0x0204ff68). Sets the priority bits of spriteSettings from the map cells under the entity.
// Accept sets b30 = 2 (b14 follows); reject sets b30 = 1.
#define OBJ_LIFT_ACCEPT() \
    do { \
        e->spriteSettings.b30 = 2; \
        e->spriteSettings.b14 = e->spriteSettings.b30; \
        return 1; \
    } while (0)
#define OBJ_LIFT_REJECT() \
    do { \
        e->spriteSettings.b30 = 1; \
        e->spriteSettings.b14 = e->spriteSettings.b30; \
        return 0; \
    } while (0)

int ObjLiftPrioCheck(Entity *e) {
    s32 cell;

    if ((e->layer & 0x8000) == 0) {
        cell = GetCellKindAtWorldCoords(e->x.HALF.HI, (s16)(e->y.HALF.HI - 4), 0x8000);
        if (cell != 0) {
            OBJ_LIFT_ACCEPT();
        }
        if (gameState.unk_01 == 5) {
            cell = GetCellKindAtWorldCoords(e->x.HALF.HI, e->y.HALF.HI, e->layer);
            if (cell == 0x264 || cell == 0x273) {
                OBJ_LIFT_ACCEPT();
            }
            cell = GetCellKindAtWorldCoords(e->x.HALF.HI, (s16)(e->y.HALF.HI - 4), e->layer);
            switch (cell) {
            case 0x210:
            case 0x21f:
            case 0x2e2:
            case 0x3cf:
            case 0x3d8:
            case 0x40b:
            case 0x414:
                OBJ_LIFT_ACCEPT();
            default:
                break;
            }
            OBJ_LIFT_REJECT();
        }
        cell = GetCellKindAtWorldCoords(e->x.HALF.HI, (s16)(e->y.HALF.HI - 4), e->layer);
        switch (cell) {
        case 0x210:
        case 0x21f:
        case 0x264:
        case 0x273:
        case 0x2e2:
        case 0x3cf:
        case 0x3d8:
        case 0x40b:
        case 0x414:
            OBJ_LIFT_ACCEPT();
        default:
            break;
        }
        OBJ_LIFT_REJECT();
    }
    return 0;
}
