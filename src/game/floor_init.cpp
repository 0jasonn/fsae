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

// Set-up of a floor and the choice of its parts.

typedef struct CellIdList {
    u16 ids[4];
} CellIdList;
extern const u16 rewCellKinds[4];
extern const u8 multiEventIconNos[];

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
    floorPartCells[0] = floorPartCells[1] = floorPartCells[2] = floorPartCells[3] = 0;
    takara_resetFlags();
    if (gameState.continueFlag == 0) {
        parts_init();
    }
    FrameLoad_Select();
    MultiRoomSet();
    gameState.gameMode = gameState.active != 0 ? 4 : gameState.stageNo;
    if (floorUnk01 != 0) {
        bgScreenPageDirty[drawBufferIndex] = 1;
        UpdateBgScreens();
        return;
    }
    for (i = 0; i < 4; i++) {
        if (multiEventTypes[i] != 0) {
            resource = KnifeApp_getZeldaResource_08ddcc(KnifeApp_getInstance(), 0xa3);
            QueueDma(0x600c240 + (i << 6), resource + (multiEventIconNos[multiEventTypes[i]] << 6), 0x40);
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
        floorPartCells[i] = ids.ids[playerWork[i].paletteBits.color];
        ids.ids[playerWork[i].paletteBits.color] = 0;
    }
    for (i = gameState.playerCount; i < 4; i++) {
        for (j = 0; j < 4; j++) {
            if (ids.ids[j] != 0) {
                floorPartCells[i] = ids.ids[j];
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
                    if (kind2 == rewCellKinds[k]) {
                        RewCellOne(floorPartCells[k], cell2, 0x4000);
                    }
                }
            }
            if ((u16)(kind2 - 0xf) < 4) {
                iroyukaCells[iroyukaCount].cell = kind2;
                iroyukaCells[iroyukaCount].flags = cell2;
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
    bgScreenPageDirty[drawBufferIndex] = 1;
    UpdateBgScreens();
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
        if (index != iroyukaCells[i].cell - 0xf) {
            ret = GetActTile(iroyukaCells[i].flags - 0x40, 0x4000);
            if (ret == 0x43 || ret == 6) {
                RewCellOne(0x13, iroyukaCells[i].flags, 0x4000);
            } else {
                RewCellOne(0x14, iroyukaCells[i].flags, 0x4000);
            }
        } else {
            RewCellOne(iroyukaCells[i].cell, iroyukaCells[i].flags, 0x4000);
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
    bgScreenPageDirty[drawBufferIndex] = 1;
    UpdateBgScreens();
}

// Loads the room of the staff roll: its info tables, player placement, frame and events.
void StaffrollLoad(void) {
    areaInfoTables[0] = staffrollFrameInfo.infoRows;
    MPlayerSet(&staffrollFrameInfo);
    MultiRoomInit(staffrollFrameInfo.roomNo);
    FrameSet(staffrollFrameInfo.frameNo);
    if (GetInfoAdrs(0, 0) != 0) {
        MultiEventSet((u16 *)GetInfoAdrs(0, 0), 0, 0, 0);
    }
    MultiRoomSet();
    bgScreenPageDirty[drawBufferIndex] = 1;
    UpdateBgScreens();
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
    gameState.partCursor = 0;
    gameState.unk_49 = 0;
    for (; i < 0x40; i++) {
        u8 value = i;
        partOrder[i] = value;
        data_02134a28[i] = value;
    }
    if (gameState.stageNo != 5 && gameState.stageNo != 6) {
        for (i = 0x3f; i != 0; i--) {
            other = Random() % i;
            swap = partOrder[i];
            partOrder[i] = partOrder[other];
            partOrder[other] = swap;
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
    MIi_CpuClear32(0, partHistory, 0x80);
    MIi_CpuClear32(0, pastPartHistory, 0x80);
    floorPartsFlags = 0;
}

extern "C" void takara_set(u8 *records, FRAME_INFO_ *frame, u8 kind);

// Adds a part's treasure chest records (4 bytes each, ended by 0xff) to the free entries of takaraEntries; for kind
// above 0 the cell is moved by the part's position.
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
extern const u16 singleErrorFramePairs[];
extern const u16 singleErrorPartPairs[];

// Adds entry to the recent list unless it is already there; returns 1 when it was added
int historyCheck(void *entry) {
    u8 i;
    u8 count;

    i = 0;
    count = 0;
    do {
        if (partHistory[i] == entry) {
            return 0;
        }
        if (partHistory[i] == 0) {
            break;
        }
        i = (u8)(i + 1);
        count = (u8)(count + 1);
    } while (i < 0x20);
    if (count < 0x20) {
        partHistory[count] = entry;
    }
    return 1;
}

// Returns 0 when entry is in the past list, 1 when the list has room left, 0 when it is full
int pasthistoryCheck(void *entry) {
    u8 i;

    i = 0;
    do {
        if (pastPartHistory[i] == entry) {
            return 0;
        }
        if (pastPartHistory[i] == 0) {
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
        if (frame == singleErrorFramePairs[i] && value == singleErrorFramePairs[i + 1]) {
            return 0;
        }
    }
    return 1;
}

// Same as checkSingleErrorFrame for the parts table
int checkSingleErrorParts(u8 part, u16 value) {
    u32 i;

    for (i = 0; i < 2; i += 2) {
        if (part == singleErrorPartPairs[i] && value == singleErrorPartPairs[i + 1]) {
            return 0;
        }
    }
    return 1;
}

// parts_select(frame, flags) (0x0204d950): walks the part order table (partOrder) with the cursor in game state byte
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
            if (partOrder[gameState.partCursor] >= partOrderLimits[gameState.stageNo]) {
                do {
                    gameState.partCursor = (gameState.partCursor + 1) & 0x3f;
                } while (partOrder[gameState.partCursor] >= partOrderLimits[gameState.stageNo]);
            }
            entry = &partTables[gameState.stageNo][partOrder[gameState.partCursor]];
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
        cursor = (gameState.partCursor + 1) & 0x3f;
        gameState.partCursor = cursor;
        if (partOrder[cursor] >= partOrderLimits[gameState.stageNo]) {
            continue;
        }
        entry = &partTables[gameState.stageNo][partOrder[cursor]];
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

extern const u8 mapLevelTable[];

// Map level byte of the current stage: picks a row of mapLevelTable by the stage counter and indexes it by a
// value computed from the game state
u8 get_maplevel(void) {
    u32 value;
    const u8 *row;

    if (gameState.stageNo == 2) {
        value = gameState.difficulty + 3;
        row = mapLevelTable + value * 8;
    } else {
        value = gameState.level - 1;
        row = mapLevelTable + value * 8;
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

    cursor = gameState.partCursor;
    if (gameState.continueFlag == 0) {
        for (i = 0; i < 0x20; i++) {
            pastPartHistory[i] = partHistory[i];
        }
    }
    for (i = 0; i < frame->partCount; i++) {
        part = parts_select(frame, flags);
        if (i == 0 && gameState.continueFlag == 0) {
            cursor = gameState.partCursor;
        }
        currentPartId = part->partId;
        areaInfoTables[i + 1] = part->infoRows;
        PartsSet(part->partId, frame->partPos[i * 2], frame->partPos[i * 2 + 1]);
        if (GetInfoAdrs(i + 1, 0) != 0) {
            MultiEventSet((u16 *)GetInfoAdrs(i + 1, 0), frame->partPos[i * 2], frame->partPos[i * 2 + 1], i + 1);
        }
        if (GetInfoAdrs(i + 1, 1) != 0) {
            MultiEventSet((u16 *)GetInfoAdrs(i + 1, 1), frame->partPos[i * 2], frame->partPos[i * 2 + 1], i + 1);
        }
        if (GetInfoAdrs(i + 1, 3) != 0) {
            takara_set((u8 *)GetInfoAdrs(i + 1, 3), frame, i + 1);
        }
    }
    gameState.partCursor = cursor;
}

// Start of a player count's frames in bgmIndexTable[7]: eight entries for each count from two players on. The int result
// is inferred from the code: with u8 the read of the phase flags moves up.
static inline int multiFrameSlot(u8 players) {
    u8 slot = (players >= 2 ? players - 2 : 0) * 8;
    return slot;
}

// The frame of a special floor: flags bit 0x10 picks an entry by the number of players and the low nibble of the phase
// flags, 0x40 one by the phase; without them the first entry. The flags are then copied to dst.
static inline FrameEntry *selectSpecialFrame(u8 flags, u8 *dst) {
    FrameEntry *entry;

    if (flags & 0x10) {
        u8 slot = multiFrameSlot(gameState.playerCount);
        entry = &bgmIndexTable[7][slot + (gameState.phaseFlags & 0xf) + 1];
        *dst = flags;
    } else if (flags & 0x20) {
        entry = bgmIndexTable[7];
        *dst = flags;
    } else if ((flags & 0x40) == 0) {
        entry = bgmIndexTable[7];
        *dst = flags;
    } else {
        entry = &bgmIndexTable[4][(gameState.phaseTimer - 1) + (gameState.playerCount - 2) * 2];
        *dst = flags;
    }
    return entry;
}

// frame_select() (0x0204dcc4): the frame of the current floor. A continued game (continueFlag) takes the frame that was
// saved, special floors (active) come from selectSpecialFrame and periodic stages have a table of their own. Otherwise
// stages 5 and 6 go through their nine frames in order, and the other stages draw frames from the shuffled order table
// until one fits the map level, is not one of the two broken single player frames and was not used lately.
FrameEntry *frame_select(void) {
    u32 mapLevel;
    FrameEntry *entry;
    int order;

    if (gameState.continueFlag != 0) {
        if (gameState.active != 0) {
            return selectSpecialFrame(floorPartsFlags, &gameState.phaseFlags);
        }
        if (gameState.periodicFlag != 0) {
            return data_02103d68[gameState.stageNo];
        }
        return &bgmIndexTable[gameState.stageNo][gameState.floorNo];
    }
    if (gameState.active != 0) {
        return selectSpecialFrame(gameState.phaseFlags, &floorPartsFlags);
    }
    if (gameState.periodicFlag != 0) {
        return data_02103d68[gameState.stageNo];
    }
    if (gameState.stageNo == 5 || gameState.stageNo == 6) {
        if (gameState.phaseTimer != 0) {
            gameState.floorNo += 3;
        }
        if (gameState.floorNo >= 9) {
            gameState.floorNo %= 9;
        }
        return &bgmIndexTable[gameState.stageNo][gameState.floorNo];
    }
    mapLevel = get_maplevel();
    while (TRUE) {
        do {
            gameState.unk_49 = (gameState.unk_49 + 1) & 0x3f;
            order = data_02134a28[gameState.unk_49];
        } while (order >= data_02103d78[gameState.stageNo]);
        gameState.floorNo = order;
        entry = &bgmIndexTable[gameState.stageNo][gameState.floorNo];
        if (mapLevel == entry->flags >> 30) {
            if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) == 0) {
                if (checkSingleErrorFrame(gameState.stageNo, entry->frame->frameNo) != 0) {
                    if (historyCheck(entry) != 0) {
                        return entry;
                    }
                }
            } else if (historyCheck(entry) != 0) {
                return entry;
            }
        }
    }
}

// The state variables of this unit; mwcc orders them by size.
u8 floorPartsFlags;
u8 floorUnk01;
u16 currentPartId;
u32 iroyukaIndex;
u32 iroyukaCount;
u16 floorPartCells[4];
void *partHistory[0x20];
void *pastPartHistory[0x20];
IroyukaCellEntry iroyukaCells[0x80];
