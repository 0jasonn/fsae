#include "engine/functions.h"
#include "global.h"
#include "actor/object/setcommon.h"
#include "actor/object/yuka_api.h"

// The moving floor (yuka): which players ride it and the wall probes of its four sides.

typedef struct Vars_Yuka {
    /* 00 */ u8 unk_00[0x60];
    /* 60 */ u32 yukaFlags; // bit n: player n was checked and is still pending
} Vars_Yuka;

// Wall probe: cell kind at (dx, dy) from the entity; kinds 0x43 and 0x21 are not walls.
#define BG_PROBE(dx, dy, bit)                                                \
    do {                                                                     \
        s32 probeKind = GetActTileRelativeToEntity(e, dx, dy);                            \
        if (probeKind != 0x43 && probeKind != 0x21) {                        \
            if ((u16)(probeKind - 0x14) > 0xb) {                             \
                e->wallFlags = e->wallFlags | (bit);                         \
            }                                                                \
        }                                                                    \
    } while (0)

// Tells whether the floor can carry the player: yes when bound or in motion 0x1ac, no during a jump (except jumpStatus
// 0x25), else PlCanBeMoved decides.
int rc_yukaPlMoveCheck(PlayerData *player) {
    if (player->paletteBits.bind) {
        return 1;
    }
    if (player->motionId == 0x1ac) {
        return 1;
    }
    if (player->jumpStatus != 0 && player->jumpStatus != 0x25) {
        return 0;
    }
    return PlCanBeMoved(player->entity) != 0;
}

// Updates the riders: handles each flagged player and clears the bit of one the floor can no longer carry.
void yukaCheck(Entity *e) {
    CheckPlayersOnFloor(e);
    if (VARS(Vars_Yuka, e)->yukaFlags & 1) {
        if (rc_yukaPlMoveCheck(&playerWork[0])) {
            yukaSetPlayerSide(e, playerWork[0].entity);
        } else {
            VARS(Vars_Yuka, e)->yukaFlags = VARS(Vars_Yuka, e)->yukaFlags ^ 1;
        }
    }
    if (VARS(Vars_Yuka, e)->yukaFlags & 2) {
        if (rc_yukaPlMoveCheck(&playerWork[1])) {
            yukaSetPlayerSide(e, playerWork[1].entity);
        } else {
            VARS(Vars_Yuka, e)->yukaFlags = VARS(Vars_Yuka, e)->yukaFlags ^ 2;
        }
    }
    if (VARS(Vars_Yuka, e)->yukaFlags & 4) {
        if (rc_yukaPlMoveCheck(&playerWork[2])) {
            yukaSetPlayerSide(e, playerWork[2].entity);
        } else {
            VARS(Vars_Yuka, e)->yukaFlags = VARS(Vars_Yuka, e)->yukaFlags ^ 4;
        }
    }
    if (VARS(Vars_Yuka, e)->yukaFlags & 8) {
        if (rc_yukaPlMoveCheck(&playerWork[3])) {
            yukaSetPlayerSide(e, playerWork[3].entity);
        } else {
            VARS(Vars_Yuka, e)->yukaFlags = VARS(Vars_Yuka, e)->yukaFlags ^ 8;
        }
    }
}

// Sets the wall flags of the floor's top side (ue: up) from the cells along it.
void ue_bgcheck(Entity *e, BG_BUFF_ *bgBuffer) {
    BG_PROBE(-21, -25, 0x2);
    BG_PROBE(-5, -25, 0x2);
    BG_PROBE(4, -25, 0x4);
    BG_PROBE(20, -25, 0x4);
}

// Sets the wall flags of the floor's bottom side (shita: down).
void shita_bgcheck(Entity *e, BG_BUFF_ *bgBuffer) {
    BG_PROBE(-21, 24, 0x20);
    BG_PROBE(-5, 24, 0x20);
    BG_PROBE(4, 24, 0x40);
    BG_PROBE(20, 24, 0x40);
}

// Sets the wall flags of the floor's right side (migi: right).
void migi_bgcheck(Entity *e, BG_BUFF_ *bgBuffer) {
    BG_PROBE(24, -21, 0x2000);
    BG_PROBE(24, -5, 0x2000);
    BG_PROBE(24, 4, 0x4000);
    BG_PROBE(24, 20, 0x4000);
}

// Sets the wall flags of the floor's left side (hidari: left).
void hidari_bgcheck(Entity *e, BG_BUFF_ *bgBuffer) {
    BG_PROBE(-25, -21, 0x200);
    BG_PROBE(-25, -5, 0x200);
    BG_PROBE(-25, 4, 0x400);
    BG_PROBE(-25, 20, 0x400);
}
