#include "actor/object/set53_move3.h"
#include "engine/functions.h"
#include "engine/player.h"
#include "engine/player_item.h"
#include "knife/comm/singleplay_movepartner.h"

// C++ version of a part of src/gba/gba_actor.s for the portable build: the floor under the players, holes and ledges. Same behaviour as
// the assembly, not the same bytes.

#ifdef __MWERKS__
#pragma optimize_for_size on // to fit into the space of the assembly
#endif

#define TILE_DIRECT 0x4000 // the act tile or cell kind is a tile index, not a kind
#define LAYER_MASK 0x3fff
#define LAYER_UPPER 0x8000
#define FEET 3 // the floor is tested this far below the position

#define STATE_HOLE 3
#define STATE_LEDGE_JUMP 4

// Entry with this key in a list of pairs (key, value) that ends with the key 0; NULL when there is none. Used for act tiles and cell
// kinds.
const u16 *FindPair(u32 key, const u16 *list) {
    for (; list[0] != 0; list += 2) {
        if (list[0] == key) {
            return list;
        }
    }
    return NULL;
}

// Its value, 0 when there is none.
int LookupPairValue(u16 key, const u16 *list) {
    const u16 *pair = FindPair(key, list);

    return pair != NULL ? pair[1] : 0;
}

// Floor type (PlayerData.floorType) of an act tile; 0 for plain floor. Used by the partner of the single-player mode.
int GetFloorTypeForActTile(int tile) {
    return LookupPairValue(tile, plFloorTypeTable);
}

// Finds out which cell the player stands on, counts the frames on it, and returns the type of its floor.
static int updateFloorCell(Entity *e, PlayerData *player) {
    int column = ((u16)e->x.HALF.HI & 0x3f0) >> 4;
    int row = (((u16)e->y.HALF.HI + FEET) & 0x3f0) >> 4;
    int cell = (row * 64 + column) * 2;
    int kind = GetCellKindRelativeToEntity(e, 0, FEET);
    int tile;

    if (kind & TILE_DIRECT) {
        kind = TILE_DIRECT;
    }
    if (cell != player->floorCell || kind != player->floorCellKind) {
        player->floorCell = cell;
        player->floorCellKind = kind;
        player->floorTimer = player->unk_32 != 0 ? 10 : 0; // unk_32: thrown onto the color panel of another player
        player->unk_32 = 0;
    }
    player->floorTimer = player->floorTimer == 0xff ? 0x80 : player->floorTimer + 1;
    player->prevFloorType = player->floorType;

    tile = GetActTileRelativeToEntity(e, 0, FEET);
    return tile & TILE_DIRECT ? FLOOR_UNKNOWN_TILE : GetFloorTypeForActTile(tile);
}

// Lets the floor under the player have its effect. TRUE: that has started a new state, the action that called this has to return.
BOOL PlRunFloorHandler(Entity *e) {
    PlayerData *player = playerOf(e);
    int prevCell = player->floorCell;
    u32 type;

    player->unk_10 = 0;
    type = updateFloorCell(e, player);
    player->floorType = type;
    return callFloorHandler(e, player, prevCell, type, plFloorHandlerTable[type / 4]);
}

// Moves one axis towards the middle of a cell. The position is compared without a sign.
static void pullTo(FixedPoint *position, int target) {
    position->WORD += target < (u16)position->HALF.HI ? -0x12800 : 0x12800;
}

// 0 to 2 in the middle three pixels of a cell
static inline u32 offsetFromMiddle(const FixedPoint *position) {
    return ((u16)position->HALF.HI & 0xf) - 7;
}

// A hole, here the color panel of another player (PlFloorColorPanel, by its address): pulls the player in and lets it fall. y and x take
// turns, the two frames after that do nothing. TRUE: the player falls, the fall has run.
BOOL PlFloorHole(Entity *e, PlayerData *player) {
    int phase;

    player->statusFlags |= 0x200;
    PlClearHeldObject(player);
    e->knockbackDuration = 0;
    if (e->action == STATE_HOLE) {
        return FALSE;
    }
    if (player->floorTimer >= 11) {
        PlStopMoveThisFrame(player);
    }
    phase = player->floorTimer & 3;
    if (phase == 0) {
        pullTo(&e->y, (((u16)e->y.HALF.HI + FEET) & 0xfff0) + 8);
    } else if (phase == 1) {
        pullTo(&e->x, ((u16)e->x.HALF.HI & 0xfff0) + 8);
    } else {
        return FALSE;
    }
    if (offsetFromMiddle(&e->x) >= 3 || offsetFromMiddle(&e->y) >= 3) {
        return FALSE;
    }
    FormationBreak();
    if (!(player->statusFlags & PL_STATUS_SMALL)) {
        PlCancelItems(e);
    }
    PlRunNewState(e, player, STATE_HOLE);
    return TRUE;
}

// The player can only jump off a ledge while it walks straight towards it. The boots (hitFlags) and the statusFlags 0x400 always can.
static BOOL canJumpOffLedge(const Entity *e, const PlayerData *player) {
    if (player->hitFlags != 0) {
        return TRUE;
    }
    if (player->swimState != 0 ||
        (!(player->statusFlags & 0x400) && ((player->statusFlags & 4) || (player->actionFlags & 0x40) ||
                                            (player->inputDirection & 0x80) || player->inputDirection != e->direction))) {
        return FALSE;
    }
    return TRUE;
}

// Jumps off a ledge when the player has walked against it for four frames, with the boots at once. TRUE: the jump has started and run.
BOOL PlCheckLedgeJump(Entity *e, PlayerData *player) {
    int facing = facingOf(e);
    const s8 *offset = plLedgeProbeOffsets[facing];
    const u16 *ledge;
    int tile;

    if (!canJumpOffLedge(e, player) || !PlCheckFacingWall(player) ||
        (player->facingLock != 0 && e->direction >> 2 != e->animationState)) {
        e->subtimer = 0;
        return FALSE;
    }
    tile = GetActTileRelativeToEntity(e, offset[0], offset[1]);
    ledge = FindPair(tile, plLedgeTileLists[facing]);
    if (ledge == NULL) {
        return FALSE;
    }
    player->pushTimer = 0x80;
    if (player->hitFlags == 0) {
        int frames = e->subtimer + 1;

        e->subtimer = frames;
        if (frames < 4) {
            return FALSE;
        }
    }
    e->animationState = ledge[1] - 1;
    player->jumpStatus = 0x81;
    PlRunNewState(e, player, STATE_LEDGE_JUMP);
    return TRUE;
}

// A jump that starts below one of the cells 0xcd to 0xd0 of the upper floor brings the player up there. Used when the jump item starts.
void PlCheckJumpToUpperFloor(PlayerData *player) {
    Entity *e = player->entity;
    Entity *effect;
    u32 kind;

    if (e->layer & LAYER_UPPER) {
        return;
    }
    kind = GetCellKindAtWorldCoords((u16)e->x.HALF.HI, (u16)e->y.HALF.HI - 4, LAYER_UPPER);
    if (kind - 0xcd >= 4) {
        return;
    }
    e->layer = (e->layer & LAYER_MASK) | LAYER_UPPER;
    e->spriteSettings.drawWhileHidden = 0;
    e->spriteSettings.affineSlot = 0;
    e->spriteSettings.oamPriority = 1;
    e->spriteSettings.drawList = 1;
    playerOf(e)->jumpStatus |= 8;
    effect = GetSetWork(0x4e, e->type, 0);
    if (effect != NULL) {
        int y = e->y.HALF.HI - 4;

        effect->x.HALF.HI = e->x.HALF.HI;
        effect->y.HALF.HI = y;
        e->y.HALF.HI = y - 6;
    }
}
