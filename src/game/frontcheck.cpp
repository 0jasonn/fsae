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
#include "engine/objwork.h"
#include "game/make_map_screen.h"
#include "game/multiplay.h"
#include "game/autoset.h"
#include "engine/blend_request.h"
#include "game/iroyuka.h"
#include "game/bganm_data.h"
#include "game/map.h"

// Front check, moving blocks, doors, the room's auto-placed objects and the background animations: FrontCheck,
// FrontCheckAF, SetMoveBlockByKind, setmoveblock, openDoor, MakeMapScreen, AutoSet, BgAnm, BgAnmInit,
// Set1BlockOshiYoyaku.

// X / y offset of the cell in front of an actor, indexed by animationState & 6
static const s16 frontCheckOffsets[] = {0, -12, 12, 0, 0, 12, -12, 0};
// Random frame times of the background animations (bgAnmRandomTimes[0])
static const u16 bgAnmRandomTimes0[] = {1, 3, 5, 7, 10, 20, 150, 180};
// Cell kind PuyoAnkyo (map.cpp) writes, by the bits of the four neighbours that are blockers
extern const u16 puyoAnkyoCellTable[] = {
    0x159, 0x168, 0x16b, 0x16e, 0x169, 0x171, 0x16f, 0x172,
    0x16a, 0x16c, 0x174, 0x173, 0x16d, 0x170, 0x175, 0x158,
};
// The auto-placed objects of the two layers: cell kind, object kind, object id and type word (AutoSetEntry)
static const u16 autoSetCellsLayer1[] = {
    0x25, 0x6, 0x29, 0x0,  0x26, 0x6, 0x29, 0x1,  0x27, 0x6, 0x29, 0x2,
    0x2b, 0x6, 0x35, 0x1,  0xa5e, 0x6, 0x35, 0x1,  0x2c, 0x6, 0x35, 0x0,
    0xa5f, 0x6, 0x35, 0x0,  0x17b, 0x6, 0x57, 0x0,  0x17c, 0x6, 0x57, 0x1,
    0x17d, 0x6, 0x57, 0x2,
    0xffff,
};
static const u16 autoSetCellsLayer2[] = {
    0x21, 0x6, 0x29, 0x0,  0x22, 0x6, 0x29, 0x1,  0x23, 0x6, 0x29, 0x2,
    0x29, 0x6, 0x35, 0x1,  0x4e1, 0x6, 0x35, 0x1,  0x4e3, 0x6, 0x35, 0x1,
    0x2a, 0x6, 0x35, 0x0,  0x4e2, 0x6, 0x35, 0x0,  0x4e4, 0x6, 0x35, 0x0,
    0x17b, 0x6, 0x57, 0x0,  0x17c, 0x6, 0x57, 0x1,  0x17d, 0x6, 0x57, 0x2,
    0xffff,
};
// X / y offset of a door from the actor that opens it, indexed by (type2 & 3)
static const s16 doorSpawnOffsets[] = {0, -16, 16, 0, 0, 16, -16, 0};
static const u16 bgAnmRandomTimes1[] = {16, 48, 96, 192, 16, 48, 96, 192};
static const u16 bgAnmRandomTimes2[] = {16, 48, 16, 96, 16, 192, 16, 16};
// Tables of random frame times, selected by the low byte of a script's time word
static const u16 *const bgAnmRandomTimes[] = {bgAnmRandomTimes0, bgAnmRandomTimes1, bgAnmRandomTimes2};
// Map words written when a pushed block starts to slide, per direction
static const u16 frontCheck_blockMapWords[] = {0x400c, 0x400d, 0x400a, 0x400b};
// Pixel offset in front of an actor per direction
static const DirDelta frontCheck_offsets[] = {{0, -12}, {12, 0}, {0, 12}, {-12, 0}};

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
        playerWork[e->type].itemsBlocked = 1;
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
// (when the animation has a frame and the player is not flagged) it adds a record to shikakeRecords. Returns TRUE only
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
    offset = &frontCheckOffsets[pairIndex];
    cell = (u16)(((e->x.HALF.HI + offset[0] - mapState.originX) >> 4) |
                 (((e->y.HALF.HI + offset[1] - mapState.originY) >> 4) << 6));
    kind = GetActTileForCellKind(GetCellKind(cell, e->layer));
    switch (kind) {
    case 0x3d:
        if ((player->pushDirection & 0x80) == 0) {
            if (e->frame != 0) {
                count = shikakeRecordCount;
                if (count < 0x10) {
                    u32 *record;
                    word = (cell & 0xfff) | ((((player->pushDirection & 6) << 16) | 0x1000000) | (e->layer & 0xc000));
                    record = &shikakeRecords[count * 2];
                    record[0] = word;
                    record[1] = (u32)e;
                    shikakeRecordCount = count + 1;
                }
                return TRUE;
            }
        }
        break;
    case 0x27:
    case 0x28:
    case 0x29:
        if (player->heldObject == 1) {
            count = shikakeRecordCount;
            if (count < 0x10) {
                u32 *record;
                word = (cell & 0xfff) | ((((e->animationState & 6) << 16) | 0x2000000) | (e->layer & 0xc000));
                record = &shikakeRecords[count * 2];
                record[0] = word;
                record[1] = (u32)e;
                shikakeRecordCount = count + 1;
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
        if (cell == playerPushCells[i]) {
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
    playerPushCells[e->type] = cell;
}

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
    door->x.HALF.HI = e->x.HALF.HI + doorSpawnOffsets[(door->type2 & 3) * 2];
    door->y.HALF.HI = e->y.HALF.HI + doorSpawnOffsets[(door->type2 & 3) * 2 + 1];
    VARS(Vars_OpenDoor, door)->openPhase = 2;
    cell = ((door->x.HALF.HI - mapState.originX) >> 4) | (((door->y.HALF.HI - mapState.originY) >> 4) << 6);
    ((u16 *)bg)[cell + 2] = 0;
    RegistObjWork(6, door);
}

// MakeMapScreen (0x0202382c): expands a layer's screen block (64x64 cell entries) into the map screen. Every cell
// entry selects four 16-bit tile values (2x2) from the buffer's tile data, written to two consecutive rows of the
// 128 wide map (the second row is 0x80 entries further).
void MakeMapScreen(u16 *map, BG_BUFF_ *buffer) {
    u16 *screen = buffer->screen;
    u16 row;
    u16 group;
    u16 *tile;

    for (row = 0; row < 0x40; row++) {
        for (group = 0; group < 0x10; group++) {
            tile = (u16 *)buffer->unk_7004 + (screen[0] << 2);
            map[0] = tile[0];
            map[1] = tile[1];
            map[0x80] = tile[2];
            map[0x81] = tile[3];
            tile = (u16 *)buffer->unk_7004 + (screen[1] << 2);
            map[2] = tile[0];
            map[3] = tile[1];
            map[0x82] = tile[2];
            map[0x83] = tile[3];
            tile = (u16 *)buffer->unk_7004 + (screen[2] << 2);
            map[4] = tile[0];
            map[5] = tile[1];
            map[0x84] = tile[2];
            map[0x85] = tile[3];
            tile = (u16 *)buffer->unk_7004 + (screen[3] << 2);
            map[6] = tile[0];
            map[7] = tile[1];
            map[0x86] = tile[2];
            map[0x87] = tile[3];
            screen += 4;
            map += 8;
        }
        map += 0x80;
    }
}

// AutoSet(), 0x02023940: walks every cell of the room (rows of 0x40 cells). For each cell it looks the first-layer
// kind up in autoSetCellsLayer1 and, if nothing matched there, the second-layer kind in autoSetCellsLayer2; a match spawns the
// listed object at the cell centre on the current layer (mapState.spawnLayer) and registers it in its work list.
void AutoSet(void) {
    const AutoSetEntry *entry;
    u16 cell;
    u16 rows;
    BOOL found;
    Entity *obj;
    u16 y;
    u16 x;
    u16 cols;

    cell = 0;
    cols = mapState.limitX >> 4;
    rows = mapState.limitY >> 4;

    for (y = 0; y < rows; y++) {
        for (x = 0; x < cols; x++, cell++) {
            found = FALSE;
            entry = (const AutoSetEntry *)autoSetCellsLayer1;
            do {
                if (entry->cellKind == GetCellKind(cell, 0x8000)) {
                    obj = GetObjWork();
                    if (obj != NULL) {
                        obj->objKind = entry->objKind;
                        obj->objId = entry->objId;
                        obj->type = entry->typeWord;
                        obj->type2 = entry->typeWord >> 8;
                        obj->x.HALF.HI = ((cell & 0x3f) << 4) + 8;
                        obj->y.HALF.HI = ((cell & 0xfc0) >> 2) + 8;
                        obj->layer = mapState.spawnLayer | 0x8000;
                        RegistObjWork(objKindListNo[entry->objKind & 0xff], obj);
                    }
                    found = TRUE;
                    break;
                }
                entry++;
            } while (entry->cellKind != 0xffff);
            if (!found) {
                entry = (const AutoSetEntry *)autoSetCellsLayer2;
                do {
                    if (entry->cellKind == GetCellKind(cell, 0x4000)) {
                        obj = GetObjWork();
                        if (obj != NULL) {
                            obj->objKind = entry->objKind;
                            obj->objId = entry->objId;
                            obj->type = entry->typeWord;
                            obj->type2 = entry->typeWord >> 8;
                            obj->x.HALF.HI = ((cell & 0x3f) << 4) + 8;
                            obj->y.HALF.HI = ((cell & 0xfc0) >> 2) + 8;
                            obj->layer = mapState.spawnLayer | 0x4000;
                            RegistObjWork(objKindListNo[entry->objKind & 0xff], obj);
                        }
                        break;
                    }
                    entry++;
                } while (entry->cellKind != 0xffff);
            }
        }
        cell += 0x40 - cols;
    }
}

// Background animation of tiles and palettes, driven by scripts (game/bganm_data.cpp) in eight slots.

// One background animation slot (8 bytes, bgAnmSlots holds 8 of them).
typedef struct BgAnmSlot {
    const BgAnmEntry *cur; // 0x00: entry being played, NULL when the slot is idle
    u16 unk_04;
    u16 timer; // 0x06: frames left before the next entry
} BgAnmSlot;

extern BgAnmSlot bgAnmSlots[];

u16 getanmcnt(u32 *time);
void SendBgAnmData(u32 *records);

// Advances every active slot by one frame and loads the next entry when the timer runs out.
void BgAnm(void) {
    u8 advanced;
    BgAnmSlot *slot;
    u16 count;

    advanced = 0;
    slot = bgAnmSlots;
    count = 9;
    count--;
    do {
        if (slot->cur == NULL) {
            break;
        }
        slot->timer--;
        if (slot->timer == 0) {
            if (advanced == 0) {
                if (blendRequest.blendEnabled == 0) {
                    SendBgAnmData((u32 *)slot->cur->records);
                }
                slot->timer = getanmcnt((u32 *)&slot->cur->time);
                slot->cur = slot->cur + 1;
                if (slot->cur->records == NULL) {
                    slot->cur = (const BgAnmEntry *)((const u8 *)slot->cur - (slot->cur->time << 3));
                }
                advanced = 1;
            } else {
                slot->timer++;
            }
        }
        slot++;
        count--;
    } while (count != 0);
    UpdateIroyuka();
}

// Frame time of a script entry: the low half-word, or for a random time (bit 31) one of the table values.
u16 getanmcnt(u32 *time) {
    if ((*time & 0x80000000) == 0) {
        return (u16)*time;
    }
    return bgAnmRandomTimes[*time & 0xff][Random() & 7];
}

// Sends the transfer records at a script entry (until the record with bit 31 clear): a character block to VRAM or a
// palette, depending on bit 28 of the first word.
void SendBgAnmData(u32 *records) {
    u32 *rec;
    u8 *resource;
    s32 count;
    u32 low;

    rec = records;
    while (1) {
        resource = KnifeApp_getZeldaResource_08ddcc(KnifeApp_getInstance(), rec[1]);
        low = *(u16 *)rec;
        count = ((u8 *)rec)[2] + 1;
        if (((rec[0] >> 28) & 1) != 0) {
            CgPalletSet((u16 *)resource, low >> 5, count);
        } else {
            MIi_CpuCopyFast(resource, (void *)(low + 0x8000 + 0x6000000), count << 5);
        }
        if ((rec[0] >> 31) == 0) {
            break;
        }
        rec += 2;
    }
}

// Starts the animation slots from a list of script ids, ended by 0xffff.
void BgAnmInit(u16 *ids) {
    BgAnmSlot *slot;
    const BgAnmEntry *entry;
    u16 index;

    index = *ids;
    slot = bgAnmSlots;
    if (index == 0xffff) {
        return;
    }
    do {
        entry = bgAnmScripts[index];
        slot->cur = entry;
        slot->timer = getanmcnt((u32 *)&entry->time);
        ids++;
        index = *ids;
        slot++;
    } while (index != 0xffff);
}

// Reserves the cell at (a, b) for a pushed block (oshi: push, yoyaku: reservation): sets tile 0x401e when its act tile
// is 1, 2, 3 or 0x23.
void Set1BlockOshiYoyaku(u16 a, u16 b) {
    int kind;

    kind = GetActTileForCellKind(GetCellKind(a, b));
    if (kind != 2 && kind != 3 && kind != 1 && kind != 0x23) {
        return;
    }
    SetTileIndex(0x401e, a, b);
}

// Whether the cell at (a, b) is of block kind 0x401e.
BOOL Check1BlockOshiYoyaku(u16 a, u16 b) {
    return GetActTileForCellKind(GetCellKind(a, b)) == 0x401e;
}
