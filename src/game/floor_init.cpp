#include "engine/functions.h"
#include "game/cell_random.h"
#include "game/native.h"
#include "game/stopblock.h"
#include "global.h"
#include "engine/floor_parts_state.h"
#include "engine/player.h"
#include "engine/local_player_index.h"
#include "engine/vblank_request.h"
#include "engine/em12_type_masks.h"
#include "actor/enemy/enemycommon.h"
#include "actor/enemy/demo_loader.h"
#include "actor/enemy/rewcell_one.h"
#include "game/frame_load.h"
#include "game/map.h"
#include "game/magic_takara.h"
#include "types.h"
#include "engine/misc.h"
#include "game/iroyuka_2.h"
#include "ui/staffroll.h"
#include "game/takara.h"

// floor_init.cpp: 0x0204cdd8 .. 0x0204dcc4, set-up of a floor and the choice of its parts. Address -> name:
//   0x0204cdd8 FloorInit, 0x0204d380 ChangeIroyuka, 0x0204d3ac UpdateIroyuka, 0x0204d50c YouseiDemoLoad,
//   0x0204d5a4 StaffrollLoad, 0x0204d634 GetInfoAdrs, 0x0204d650 parts_init, 0x0204d788 takara_set,
//   0x0204d834 historyCheck, pasthistoryCheck, checkSingleErrorFrame, checkSingleErrorParts, 0x0204d950 parts_select,
//   0x0204daf4 get_maplevel, 0x0204db38 parts_set

typedef struct CellIdList {
    u16 ids[4];
} CellIdList;
extern const u16 data_020d7d74[4];
extern const u8 data_02103cdc[];

// FloorInit (0x0204cdd8): sets up a floor. Clears the per-floor state, loads the frame and its rooms, copies the tiles
// that depend on the players, draws the cell kinds of the four players and rewrites the random cells and the iroyuka
// cells of the map.
void FloorInit(void) {
    int k;
    u16 kind2;
    u8 y;
    int ret;
    u8 x;
    s32 j;
    u16 cell;
    u8 *resource;
    u16 rewCellA;
    u8 i;
    u8 y2;
    u8 x2;
    u16 rewCellB;
    u16 cell2;
    u16 kind;
    floorUnk01 = 0;
    em12_typeMasks[0] = em12_typeMasks[1] = em12_typeMasks[2] = em12_typeMasks[3] = em12_typeMasks[4] = 0;
    itemRegistCount = 0;
    for (i = 0; i < 8; i++) {
        itemRegistIds[i] = 0;
    }
    for (i = 0; i < 4; i++) {
        multiEventTypes[i] = 0;
    }
    for (i = 0; i < 5; i++) {
        areaInfoTables[i] = 0;
    }
    data_0216f82c[0] = data_0216f82c[1] = data_0216f82c[2] = data_0216f82c[3] = 0;
    takara_resetFlags();
    if (gameState.continueFlag == 0) {
        parts_init();
    }
    FrameLoad_Select();
    MultiRoomSet();
    gameState.gameMode = gameState.active != 0 ? 4 : gameState.stageNo;
    if (floorUnk01 != 0) {
        data_021348f4[drawBufferIndex] = 1;
        func_0208309c();
        return;
    }
    for (i = 0; i < 4; i++) {
        if (multiEventTypes[i] != 0) {
            resource = KnifeApp_getZeldaResource_08ddcc(KnifeApp_getInstance(), 0xa3);
            QueueDma(0x600c240 + (i << 6), resource + (data_02103cdc[multiEventTypes[i]] << 6), 0x40);
        }
    }
    if (gameState.stageNo != 1) {
        resource = KnifeApp_getZeldaResource_08ddcc(KnifeApp_getInstance(), 0xa4);
        MIi_CpuCopyFast(resource + (playerWork[localPlayerIndex].paletteBits.color << 7), (void *)0x600cc00, 0x40);
        MIi_CpuCopyFast(resource + (playerWork[localPlayerIndex].paletteBits.color << 7) + 0x40, (void *)0x600d000, 0x40);
    }
    iroyukaIndex = iroyukaCount = 0;
    CellIdList ids = { { 0x176, 0x177, 0x178, 0x179 } };
    for (i = 0; i < gameState.playerCount; i++) {
        data_0216f82c[i] = ids.ids[playerWork[i].paletteBits.color];
        ids.ids[playerWork[i].paletteBits.color] = 0;
    }
    for (i = gameState.playerCount; i < 4; i++) {
        for (j = 0; j < 4; j++) {
            if (ids.ids[j] != 0) {
                data_0216f82c[i] = ids.ids[j];
                ids.ids[j] = 0;
                break;
            }
        }
    }
    rewCellA = Random() % gameState.playerCount + 0xf;
    rewCellB = Random() % gameState.playerCount + 0x176;
    for (y = 1; y < 0x40; y++) {
        for (x = 0; x < 0x40; x++) {
            cell = ((x << 4) >> 4) | (((y << 4) >> 4) << 6);
            kind = GetCellKind(cell, 0x4000);
            if (kind == 0x15) {
                RewCellOne(rewCellA, cell, 0x4000);
            }
            if (kind == 0x17a) {
                RewCellOne(rewCellB, cell, 0x4000);
            }
            random_baneyuka_set(kind, cell);
            random_ochiba_set(kind, cell);
            random_rupeemizu_set(kind, cell);
            random_ochiba_set(GetCellKind(cell, 0x8000), cell);
        }
    }
    for (y2 = 1; y2 < 0x40; y2++) {
        for (x2 = 0; x2 < 0x40; x2++) {
            cell2 = ((x2 << 4) >> 4) | (((y2 << 4) >> 4) << 6);
            kind2 = GetCellKind(cell2, 0x4000);
            if (kind2 >= 0x176 && kind2 <= 0x179) {
                for (k = 0; k < 4; k++) {
                    if (kind2 == data_020d7d74[k]) {
                        RewCellOne(data_0216f82c[k], cell2, 0x4000);
                    }
                }
            }
            if ((u16)(kind2 - 0xf) < 4) {
                data_0216f934[iroyukaCount].cell = kind2;
                data_0216f934[iroyukaCount].flags = cell2;
                iroyukaCount = iroyukaCount + 1;
                if (kind2 - 0xf != localPlayerIndex) {
                    ret = GetActTile(cell2 - 0x40, 0x4000);
                    if (ret == 0x43 || ret == 6) {
                        RewCellOne(0x13, cell2, 0x4000);
                    } else {
                        RewCellOne(0x14, cell2, 0x4000);
                    }
                }
            }
        }
    }
    nativeInitialize(0);
    nativeInitialize(1);
    magic_takara(0);
    magic_takara(1);
    StopBlockPreProcess();
    data_021348f4[drawBufferIndex] = 1;
    func_0208309c();
}

// Sets the pending iroyuka index (value + 1) when the game state is not 1 and there are cell entries
void ChangeIroyuka(u8 value) {
    if (gameState.stageNo != 1 && iroyukaCount != 0) {
        iroyukaIndex = value + 1;
    }
}

// UpdateIroyuka() (0x0204d3ac): when a pending index is set and no blend is running, walks the table and
// rewrites the cells it lists, then copies the two halves of the palette block of the selected player to VRAM
void UpdateIroyuka(void) {
    u8 *resource;
    u8 index;
    u32 i;
    int ret;
    u32 paletteIdx;
    PlayerData *player;

    if (iroyukaIndex == 0) {
        return;
    }
    if (blendRequest.blendEnabled != 0) {
        return;
    }
    resource = KnifeApp_getZeldaResource_08ddcc(KnifeApp_getInstance(), 0xa4);
    index = (u8)(iroyukaIndex - 1);
    for (i = 0; i < iroyukaCount; i++) {
        if (index != data_0216f934[i].cell - 0xf) {
            ret = GetActTile(data_0216f934[i].flags - 0x40, 0x4000);
            if (ret == 0x43 || ret == 6) {
                RewCellOne(0x13, data_0216f934[i].flags, 0x4000);
            } else {
                RewCellOne(0x14, data_0216f934[i].flags, 0x4000);
            }
        } else {
            RewCellOne(data_0216f934[i].cell, data_0216f934[i].flags, 0x4000);
        }
    }
    player = &playerWork[index];
    paletteIdx = player->paletteBits.color;
    SetDataVBlank(resource + (paletteIdx << 7), (void *)0x0600cc00, 0x40);
    paletteIdx = player->paletteBits.color;
    SetDataVBlank(resource + (paletteIdx << 7) + 0x40, (void *)0x0600d000, 0x40);
    iroyukaIndex = 0;
}

// YouseiDemoLoad (0x0204d50c): loads the frame record of the current demo, then the room, the events and the frame.
extern "C" void YouseiDemoLoad(void);

void YouseiDemoLoad(void) {
    FRAME_INFO_ *frame;

    frame = youseiFrameTable[gameState.stageNo];
    areaInfoTables[0] = frame->infoRows;
    MultiRoomInit(frame->roomNo);
    FrameSet(frame->frameNo);
    if (GetInfoAdrs(0, 0) != 0) {
        MultiEventSet((u16 *)GetInfoAdrs(0, 0), 0, 0, 0);
    }
    MultiRoomSet();
    data_021348f4[drawBufferIndex] = 1;
    func_0208309c();
}

void StaffrollLoad(void) {
    areaInfoTables[0] = staffrollFrameInfo.infoRows;
    MPlayerSet(&staffrollFrameInfo);
    MultiRoomInit(staffrollFrameInfo.roomNo);
    FrameSet(staffrollFrameInfo.frameNo);
    if (GetInfoAdrs(0, 0) != 0) {
        MultiEventSet((u16 *)GetInfoAdrs(0, 0), 0, 0, 0);
    }
    MultiRoomSet();
    data_021348f4[drawBufferIndex] = 1;
    func_0208309c();
}

// Info table of 16 rows (one per area), each row with one pointer per kind

// Pointer stored for (area, kind), or NULL when the area has no row
const u8 *GetInfoAdrs(u8 area, u8 kind) {
    const u32 *row;

    row = (const u32 *)areaInfoTables[area];
    if (row == 0) {
        return 0;
    }
    return (const u8 *)row[kind];
}

// parts_init() (0x0204d650): at the start of a run builds the part order tables (identity, shuffled with a Fisher-Yates
// pass, or a transposed 3x3 layout in modes 5 and 6) and clears the part history. The transpose reuses the shuffle's
// counters (i outer, other inner): that gives the ROM's registers.
void parts_init(void) {
    u32 i;
    u32 swap;
    u32 other;

    if (gameState.phaseTimer != 0) {
        return;
    }
    i = 0;
    gameState.unk_49[2] = 0;
    gameState.unk_49[0] = 0;
    for (; i < 0x40; i++) {
        u8 value = i;
        data_021349e8[i] = value;
        data_02134a28[i] = value;
    }
    if (gameState.stageNo != 5 && gameState.stageNo != 6) {
        for (i = 0x3f; i != 0; i--) {
            other = Random() % i;
            swap = data_021349e8[i];
            data_021349e8[i] = data_021349e8[other];
            data_021349e8[other] = swap;
        }
        for (i = 0x3f; i != 0; i--) {
            other = Random() % i;
            swap = data_02134a28[i];
            data_02134a28[i] = data_02134a28[other];
            data_02134a28[other] = swap;
        }
    } else {
        for (i = 0; i < 3; i++) {
            for (other = 0; other < 3; other++) {
                data_02134a28[i * 3 + other] = i + other * 3;
            }
        }
    }
    OSi_CpuClear32(0, data_0216f834, 0x80);
    OSi_CpuClear32(0, data_0216f8b4, 0x80);
    floorPartsFlags = 0;
}

extern "C" void takara_set(u8 *records, FRAME_INFO_ *frame, u8 kind);

void takara_set(u8 *records, FRAME_INFO_ *frame, u8 kind) {
    TakaraEntry *entry;
    u8 i;
    u8 *frameOffsets;
    s32 kindBits;
    u16 x;
    u16 y;

    frameOffsets = (u8 *)frame + (kind - 1) * 2;
    kindBits = (kind << 5) & 0xe0;
    entry = takaraEntries;
    for (i = 0; i < 0x20 && records[0] != 0xff; i++, entry++) {
        if (entry->id == 0xffff) {
            x = records[0];
            y = records[1];
            if (kind != 0) {
                x = (u16)(x + frameOffsets[4]);
                y = (u16)(y + frameOffsets[5]);
            }
            entry->id = (u16)(x | (y << 6));
            entry->handlerIndex = (records[2] & 0x1f) | kindBits;
            entry->flags = records[3];
            records += 4;
        }
    }
}

// Pairs of (key, value) u16 entries used by the single error checks
extern const u16 data_02103cd4[];
extern const u16 data_02103cd8[];

// Adds entry to the recent list unless it is already there; returns 1 when it was added
int historyCheck(void *entry) {
    u8 i;
    u8 count;

    i = 0;
    count = 0;
    do {
        if (data_0216f834[i] == entry) {
            return 0;
        }
        if (data_0216f834[i] == 0) {
            break;
        }
        i = (u8)(i + 1);
        count = (u8)(count + 1);
    } while (i < 0x20);
    if (count < 0x20) {
        data_0216f834[count] = entry;
    }
    return 1;
}

// Returns 0 when entry is in the past list, 1 when the list has room left, 0 when it is full
int pasthistoryCheck(void *entry) {
    u8 i;

    i = 0;
    do {
        if (data_0216f8b4[i] == entry) {
            return 0;
        }
        if (data_0216f8b4[i] == 0) {
            return 1;
        }
        i = (u8)(i + 1);
    } while (i < 0x20);
    return 0;
}

// Returns 0 when (frame, value) is one of the two listed pairs, 1 otherwise
int checkSingleErrorFrame(u8 frame, u16 value) {
    u32 i;

    for (i = 0; i < 2; i += 2) {
        if (frame == data_02103cd4[i] && value == data_02103cd4[i + 1]) {
            return 0;
        }
    }
    return 1;
}

// Same as checkSingleErrorFrame for the parts table
int checkSingleErrorParts(u8 part, u16 value) {
    u32 i;

    for (i = 0; i < 2; i += 2) {
        if (part == data_02103cd8[i] && value == data_02103cd8[i + 1]) {
            return 0;
        }
    }
    return 1;
}

// parts_select(frame, flags) (0x0204d950): walks the part order table (data_021349e8) with the cursor in game state byte
// 0x4b until it finds a part of the current map level whose style bit (flags & 0x1f) is free and that is made for the
// current player count, and which passes the history checks (the wireless mode skips the single-error test).
PartRecord *parts_select(FRAME_INFO_ *frame, u32 flags) {
    u8 mapLevel;
    u32 styleBit;
    u8 mode;
    u8 cursor;
    PartEntry *entry;
    u32 entryFlags;
    PartRecord *part;

    mapLevel = get_maplevel();
    if (gameState.continueFlag != 0 && gameState.unk_8f == 0) {
        mode = gameState.savedMapLevel;
        styleBit = flags & 0x1f;
        while (TRUE) {
            if (data_021349e8[gameState.unk_49[2]] >= data_02103d48[gameState.stageNo]) {
                do {
                    gameState.unk_49[2] = (gameState.unk_49[2] + 1) & 0x3f;
                } while (data_021349e8[gameState.unk_49[2]] >= data_02103d48[gameState.stageNo]);
            }
            entry = &data_02103d88[gameState.stageNo][data_021349e8[gameState.unk_49[2]]];
            entryFlags = entry->flags;
            if (mode != entryFlags >> 30) {
                continue;
            }
            if ((entryFlags & (1 << styleBit)) == 0) {
                part = entry->part;
                if (part->playerCount == gameState.playerCount) {
                    if (pasthistoryCheck(entry) != 0) {
                        return part;
                    }
                }
            }
        }
    }
    styleBit = flags & 0x1f;
    while (TRUE) {
        cursor = (gameState.unk_49[2] + 1) & 0x3f;
        gameState.unk_49[2] = cursor;
        if (data_021349e8[cursor] >= data_02103d48[gameState.stageNo]) {
            continue;
        }
        entry = &data_02103d88[gameState.stageNo][data_021349e8[cursor]];
        if (mapLevel != entry->flags >> 30) {
            continue;
        }
        gameState.savedMapLevel = mapLevel;
        if ((entry->flags & (1 << styleBit)) == 0) {
            part = entry->part;
            if (part->playerCount == gameState.playerCount) {
                if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) == 0) {
                    if (checkSingleErrorParts(gameState.stageNo, part->partId) != 0) {
                        if (historyCheck(entry) != 0) {
                            return part;
                        }
                    }
                } else {
                    if (historyCheck(entry) != 0) {
                        return part;
                    }
                }
            }
        }
    }
}

extern const u8 data_02103dc4[];

// Map level byte of the current stage: picks a row of data_02103dc4 by the stage counter and indexes it by a
// value computed from the game state
u8 get_maplevel(void) {
    u32 value;
    const u8 *row;

    if (gameState.stageNo == 2) {
        value = gameState.difficulty + 3;
        row = data_02103dc4 + value * 8;
    } else {
        value = gameState.level - 1;
        row = data_02103dc4 + value * 8;
    }
    return row[Random() & 7];
}

// parts_set(frame, flags) (0x0204db38): places the parts of a frame. Each part is chosen by parts_select, registered
// in the info tables and passed to PartsSet with the position bytes of the frame; the event and treasure lists of the
// part's area (index + 1) are loaded too. The part cursor (game state byte 0x4b) is restored at the end.
void parts_set(FRAME_INFO_ *frame, u32 flags) {
    u8 i;
    u8 cursor;
    PartRecord *part;

    cursor = gameState.unk_49[2];
    if (gameState.continueFlag == 0) {
        for (i = 0; i < 0x20; i++) {
            data_0216f8b4[i] = data_0216f834[i];
        }
    }
    for (i = 0; i < frame->unk_02[0]; i++) {
        part = parts_select(frame, flags);
        if (i == 0 && gameState.continueFlag == 0) {
            cursor = gameState.unk_49[2];
        }
        currentPartId = part->partId;
        areaInfoTables[i + 1] = part->infoRows;
        PartsSet(part->partId, frame->unk_02[2 + i * 2], frame->unk_02[3 + i * 2]);
        if (GetInfoAdrs(i + 1, 0) != 0) {
            MultiEventSet((u16 *)GetInfoAdrs(i + 1, 0), frame->unk_02[2 + i * 2], frame->unk_02[3 + i * 2], i + 1);
        }
        if (GetInfoAdrs(i + 1, 1) != 0) {
            MultiEventSet((u16 *)GetInfoAdrs(i + 1, 1), frame->unk_02[2 + i * 2], frame->unk_02[3 + i * 2], i + 1);
        }
        if (GetInfoAdrs(i + 1, 3) != 0) {
            takara_set((u8 *)GetInfoAdrs(i + 1, 3), frame, i + 1);
        }
    }
    gameState.unk_49[2] = cursor;
}

// The state variables of this unit; mwcc orders them by size.
u8 floorPartsFlags;
u8 floorUnk01;
u16 currentPartId;
u32 iroyukaIndex;
u32 iroyukaCount;
u16 data_0216f82c[4];
void *data_0216f834[0x20];
void *data_0216f8b4[0x20];
IroyukaCellEntry data_0216f934[0x80];
