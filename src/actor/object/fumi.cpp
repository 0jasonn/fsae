#include "engine/functions.h"
#include "global.h"
#include "actor/object/fumi_api.h"

// Step switch checks (module fumi; fumi = stepping on).

typedef struct Vars_Fumi {
    /* 00 */ u8 unk_00[0x78];
    /* 78 */ u16 cellEvent; // result of GetTileIndex, 0xffff when none
    /* 7a */ u16 cellKind;  // result of GetCellKind for the last cell
    /* 7c */ u16 cell;      // cell of the actor with the grid origin
    /* 7e */ u8 event;      // argument of SetCollisionData
} Vars_Fumi;

// For a switch that is up: returns the bit mask of the players on it. With none, returns 0x10 when the cell kind shows
// that something else was put there (and remembers that tile and its collision), else 0.
int fumiCheck(Entity *e) {
    int result;
    int kind;

    result = GetTouchingPlayerMask(e);
    if (result != 0) {
        VARS(Vars_Fumi, e)->cellEvent = 0xffff;
        return result;
    }
    kind = GetCellKind(VARS(Vars_Fumi, e)->cell, e->layer);
    if (kind == 0x148 || kind == 0x14a || kind == VARS(Vars_Fumi, e)->cellKind) {
        return 0;
    }
    VARS(Vars_Fumi, e)->cellEvent = GetTileIndex(VARS(Vars_Fumi, e)->cell, e->layer);
    VARS(Vars_Fumi, e)->event = GetCollisionData(VARS(Vars_Fumi, e)->cell, e->layer);
    return 0x10;
}

// For a switch that is down: returns the bit mask of the players on it, else 0x10 as long as the remembered tile is
// still there, else 0.
int fumiCheck2(Entity *e) {
    int result;

    result = GetTouchingPlayerMask(e);
    if (result != 0) {
        return result;
    }
    if (VARS(Vars_Fumi, e)->cellEvent != 0xffff) {
        if (VARS(Vars_Fumi, e)->cellEvent == GetTileIndex(VARS(Vars_Fumi, e)->cell, e->layer)) {
            return 0x10;
        }
    }
    return 0;
}
