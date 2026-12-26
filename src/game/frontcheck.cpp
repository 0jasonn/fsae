#include "actor/object/frontcheck.h"
#include "engine/functions.h"
#include "global.h"
#include "game/frontcheck_af.h"
#include "engine/map_state.h"
#include "types.h"
#include "game/setmoveblock.h"
#include "engine/player.h"
#include "game/bganm_api.h"
#include "engine/bg_buff.h"

// Front check, moving blocks and doors: FrontCheck, FrontCheckAF, SetMoveBlockByKind, setmoveblock, openDoor.

// What is in front of an actor that pushes/uses (FrontCheck, 0x02022e1c): looks at the map cell the actor faces and
// reacts to keys, doors, chests and pushable blocks. Returns 0 for nothing, 1 for a door/chest, 2 for a push.
int FrontCheck(Entity *e, PlayerData *player) {
    BG_BUFF_ *buf;
    const DirDelta *delta;
    u16 cell;
    u16 kind;
    u16 cls;
    u8 attr;
    int next;
    u16 cellNext;
    int i;
    int count;
    u8 blocked;
    Entity *obj;
    Entity *spawn;
    u8 attr2;
    volatile s16 step2; // lives on the stack in the original
    s16 stepNow;
    int i2;
    int count2;
    u8 blocked2;

    buf = (BG_BUFF_ *)GetBgBuffAdrs(e->layer);
    delta = (const DirDelta *)((u8 *)frontCheck_offsets + ((e->animationState & 6) << 1));
    cell = (u16)(((e->x.HALF.HI + delta->x - mapState.originX) >> 4)
                 | (((e->y.HALF.HI + delta->y - mapState.originY) >> 4) << 6));
    kind = GetCellKind(cell, e->layer);
    cls = GetActTileForCellKind(kind);
    switch (cls) {
    case 0x4002:
        if (player->pushDirection & 0x80) {
            break;
        }
        if (e->frame == 0) {
            break;
        }
        next = cell + *(s16 *)((u8 *)cellDeltaTable + (e->animationState & ~1));
        attr = buf->attr[next];
        cls = GetActTileForCellKind(GetCellKind((u16)next, e->layer));
        if ((attr == 0 || attr >= 0x20) && cls != 0x58) {
            buf->screen[cell] = 0x4000 + 3 + (e->animationState >> 1);
            player->pushTimer = 0xa0;
            player->state = 5;
            player->statusFlags |= 1;
            e->x.HALF.LO = 0;
            e->y.HALF.LO = 0;
            e->direction = e->animationState << 2;
        }
        return 2;
    case 0x3b:
        if (player->pushDirection & 0x80) {
            break;
        }
        if (e->frame == 0) {
            break;
        }
        if (!TryUsingKey(e)) {
            break;
        }
        if ((e->layer >> 14) != 2) {
            RewCell(0x2f, cell, 0x4000);
        } else {
            RewCell(0x58, cell, 0x8000);
        }
        spawn = GetSetWork(0xf, 2, 0);
        if (spawn != NULL) {
            ObjPosCopy(e, spawn);
            spawn->x.HALF.HI += delta->x;
            spawn->y.HALF.HI += delta->y;
        }
        break;
    case 0x3a:
        if (player->pushDirection & 0x80) {
            break;
        }
        if (e->frame == 0) {
            break;
        }
        SetMoveBlockByKind(e, (u8)(player->pushDirection << 2), kind, cell);
        return 2;
    case 0x5c:
        if (player->pushDirection & 0x80) {
            break;
        }
        if (!TryUsingKey(e)) {
            break;
        }
        openDoor(e, player, buf);
        return 1;
    case 0x2a:
        if (!(keysPressed & 1)) {
            break;
        }
        if (e->animationState != 0) {
            break;
        }
        obj = player->entity;
        cellNext = (u16)(((obj->x.HALF.HI - mapState.originX) >> 4) | (((obj->y.HALF.HI - mapState.originY) >> 4) << 6));
        kind = GetCellKind(cellNext, obj->layer);
        if (GetActTileForCellKind(kind) == 0x43) {
            if (kind != playerWork[e->type].paletteBits.color + 0x176) {
                break;
            }
        }
        data_0212ceca[e->type * 0x94] = 1;
        TakaraOpen(e, cell, e->layer);
        return 1;
    case 0x4009:
        step2 = *(s16 *)((u8 *)cellDeltaTable + (e->animationState & ~1));
        if (!(player->pushDirection & 0x80) && e->frame != 0) {
            cellNext = (u16)(cell + step2);
            cls = GetActTileForCellKind(GetCellKind(cellNext, e->layer));
            if (cls == 0x48 || cls == 0x49 || cls == 0x58) {
                break;
            }
            count = gameState.playerCount;
            blocked = buf->attr[cellNext];
            for (i = 0; i < count; i++) {
                obj = playerWork[i].entity;
                if (obj != NULL) {
                    if (cellNext == (u16)(((obj->y.HALF.HI >> 4) * 64) + (obj->x.HALF.HI >> 4))) {
                        blocked = 1;
                        break;
                    }
                }
            }
            if (blocked != 0) {
                break;
            }
            buf->screen[cell] = 0x4000 + 0xa + (e->animationState >> 1);
            player->pushTimer = 0xa0;
            player->state = 5;
            player->statusFlags |= 1;
            e->x.HALF.LO = 0;
            e->y.HALF.LO = 0;
            e->direction = e->animationState << 2;
            return 2;
        }
        if (player->heldObject != 1) {
            break;
        }
        if (e->frame == 0) {
            break;
        }
        stepNow = step2;
        cellNext = (u16)(cell - stepNow);
        step2 = (u16)(cellNext - stepNow);
        cls = GetActTileForCellKind(GetCellKind(cellNext, e->layer));
        if (cls == 0x48 || cls == 0x49 || cls == 0x58) {
            break;
        }
        count2 = gameState.playerCount;
        blocked2 = buf->attr[cellNext];
        attr2 = buf->attr[(u16)step2];
        for (i2 = 0; i2 < count2; i2++) {
            obj = playerWork[i2].entity;
            if (obj != NULL && &playerWork[i2] != player && !playerWork[i2].paletteBits.partner) {
                if (cellNext == (u16)(((obj->y.HALF.HI >> 4) * 64) + (obj->x.HALF.HI >> 4))) {
                    blocked2 = 1;
                    break;
                }
            }
        }
        if (blocked2 != 0 || attr2 != 0) {
            break;
        }
        buf->screen[cell] = *(const u16 *)((const u8 *)frontCheck_blockMapWords + (e->animationState & ~1));
        player->state = 0x10;
        player->stateTimer = 0x20;
        player->statusFlags |= 1;
        e->x.HALF.LO = 0;
        e->y.HALF.LO = 0;
        return 2;
    }
    return 0;
}

// FrontCheckAF (0x020233f0): works out the map cell in front of the actor (its position plus the offset pair for its
// facing) and asks the kind of that cell. For kinds 0x27..0x29 (when the player is in special state 1) and for kind 0x3d
// (when the animation has a frame and the player is not flagged) it adds a record to data_02134bb0. Returns TRUE only
// for kind 0x3d.
BOOL FrontCheckAF(Entity *e, PlayerData *player) {
    u16 cell;
    int kind;
    u32 pairIndex;
    u8 count;
    u32 word;
    const s16 *offset;

    GetBgBuffAdrs(e->layer);
    pairIndex = e->animationState & 6;
    offset = &data_020cd704[pairIndex];
    cell = (u16)(((e->x.HALF.HI + offset[0] - mapState.originX) >> 4) |
                 (((e->y.HALF.HI + offset[1] - mapState.originY) >> 4) << 6));
    kind = GetActTileForCellKind(GetCellKind(cell, e->layer));
    switch (kind) {
    case 0x3d:
        if ((player->pushDirection & 0x80) == 0) {
            if (e->frame != 0) {
                count = data_021348e4;
                if (count < 0x10) {
                    u32 *record;
                    word = (cell & 0xfff) | ((((player->pushDirection & 6) << 16) | 0x1000000) | (e->layer & 0xc000));
                    record = &data_02134bb0[count * 2];
                    record[0] = word;
                    record[1] = (u32)e;
                    data_021348e4 = count + 1;
                }
                return TRUE;
            }
        }
        break;
    case 0x27:
    case 0x28:
    case 0x29:
        if (player->heldObject == 1) {
            count = data_021348e4;
            if (count < 0x10) {
                u32 *record;
                word = (cell & 0xfff) | ((((e->animationState & 6) << 16) | 0x2000000) | (e->layer & 0xc000));
                record = &data_02134bb0[count * 2];
                record[0] = word;
                record[1] = (u32)e;
                data_021348e4 = count + 1;
            }
        }
        break;
    }
    return FALSE;
}

// Sets the move block at cell for the kind/mode pair: kinds 0x131..0x135 each take one mode value (or any mode).
void SetMoveBlockByKind(Entity *e, u8 mode, s32 kind, u16 cell) {
    switch (kind) {
    case 0x131:
        setmoveblock(e, cell, mode);
        break;
    case 0x132:
        if (mode == 0) {
            setmoveblock(e, cell, mode);
        }
        break;
    case 0x135:
        if (mode == 8) {
            setmoveblock(e, cell, mode);
        }
        break;
    case 0x133:
        if (mode == 0x10) {
            setmoveblock(e, cell, mode);
        }
        break;
    case 0x134:
        if (mode == 0x18) {
            setmoveblock(e, cell, mode);
        }
        break;
    }
}

extern u16 data_0213493c[4]; // cell of the block each player is pushing (0xffff none)

// setmoveblock (0x02023608): player e pushes a block from the cell `cell` in direction `mode`. If the cell it moves to
// is free (or a floor-like cell), no other player pushes that cell and a free object exists, an object of kind 6, id 7
// is registered at the cell, the player enters push state 5 and the target cell is reserved.
void setmoveblock(Entity *e, u16 cell, u8 mode) {
    int target = cell + cellDeltaTable[mode >> 3];
    u32 i;
    BG_BUFF_ *buffer;
    Entity *block;
    u8 attr;

    if (Check1BlockOshiYoyaku(target, e->layer) != 0) {
        return;
    }
    buffer = (BG_BUFF_ *)GetBgBuffAdrs(e->layer);
    attr = buffer->attr[target];
    if (attr != 0 && (u8)(attr - 0x20) >= 0x10) {
        return;
    }
    for (i = 0; i < 4; i++) {
        if (cell == data_0213493c[i]) {
            return;
        }
    }
    block = GetObjWork();
    if (block == NULL) {
        return;
    }
    block->objKind = 6;
    block->objId = 7;
    block->type = 0;
    block->direction = mode;
    block->x.HALF.HI = ((cell & 0x3f) << 4) + 8;
    block->y.HALF.HI = ((cell & 0xfc0) >> 2) + 8;
    block->layer = e->layer;
    RegistObjWork(6, block);
    playerWork[e->type].pushTimer = 0xa0;
    playerWork[e->type].state = 5;
    playerWork[e->type].statusFlags |= 1;
    e->x.HALF.LO = 0;
    e->y.HALF.LO = 0;
    e->direction = mode;
    Set1BlockOshiYoyaku(target, e->layer);
    data_0213493c[e->type] = cell;
}

extern s16 data_020cd6e4[];                      // x / y offset pairs indexed by (type2 & 3)

// Fields of the door object that openDoor sets.
typedef struct Vars_OpenDoor {
    /* 00 */ u8 unk_00[0x7e];
    /* 7e */ u16 openPhase;
} Vars_OpenDoor;

// openDoor (0x0202375c): the block pushed by the player opens a door object. The door takes the position of the actor
// plus the table offset for the facing bits of the player, and the cell under the door is cleared in the background
// buffer.
void openDoor(Entity *e, PlayerData *pl, BG_BUFF_ *bg) {
    Entity *door;
    u32 cell;

    door = GetObjWork();
    if (door == NULL) {
        return;
    }
    door->objKind = 6;
    door->objId = 8;
    door->type2 = (pl->pushDirection >> 1) | 0x80;
    door->x.HALF.HI = e->x.HALF.HI + data_020cd6e4[(door->type2 & 3) * 2];
    door->y.HALF.HI = e->y.HALF.HI + data_020cd6e4[(door->type2 & 3) * 2 + 1];
    VARS(Vars_OpenDoor, door)->openPhase = 2;
    cell = ((door->x.HALF.HI - mapState.originX) >> 4) | (((door->y.HALF.HI - mapState.originY) >> 4) << 6);
    ((u16 *)bg)[cell + 2] = 0;
    RegistObjWork(6, door);
}
