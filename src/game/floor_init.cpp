#include "engine/functions.h"
#include "game/cell_random.h"
#include "global.h"
#include "types.h"
#include "game/cellcommon.h"
#include "engine/player.h"
#include "game/frame_load.h"
#include "game/native.h"
#include "game/takara.h"
#include "game/magic_takara.h"
#include "game/stopblock.h"
#include "engine/floor_parts_state.h"
#include "engine/local_player_index.h"
#include "engine/vblank_request.h"
#include "engine/em12_type_masks.h"
#include "actor/enemy/enemycommon.h"
#include "actor/enemy/demo_loader.h"
#include "actor/enemy/rewcell_one.h"
#include "game/map.h"
#include "engine/misc.h"
#include "game/iroyuka_2.h"
#include "ui/staffroll.h"
#include "game/triangle.h"
#include "game/zmem.h"
#include "game/srchcells_api.h"
#include "game/randomset.h"
#include "game/jyouchuu.h"
#include "game/area_origin.h"
#include "game/randomblock.h"
#include "actor/enemy/em12.h"
#include "game/stopblock_4.h"

// Set-up of a floor: the random cells, the choice of the frame and its parts, the treasure records, the random cell
// sets, the jyouchuu data and the stop blocks (with the iroankyo cells of set object 0x5c).

// Baneyuka random set: pairs of (cell kind, tile), ended by 0xffff
static const u16 baneyukaCellTable[] = {
    0x16, 0x1b, 0x19, 0x1e, 0x17, 0x1c, 0x18, 0x1d, 0x1a, 0x1f, 0xffff,
};

// Places the baneyuka tile at the cell of key, in layer 0 or 0x20 (picked at random)
void random_baneyuka_set(u16 key, u16 index) {
    s32 cell;

    cell = SearchCellTbl(baneyukaCellTable, key);
    if (cell == 0xffff) {
        return;
    }
    if ((Random() & 1) == 0) {
        cell = 0x20;
    }
    SetCellKind((u16)cell, index, 0x4000);
}

// Places the ochiba tile at the cell of key, chosen at random (the 0x8000 variant is used for key 0xcb)
void random_ochiba_set(u16 key, u16 index) {
    u8 state;
    FRAME_INFO_ *frame;
    u16 tile;

    state = gameState.stageNo;
    if (state != 3) {
        if (state < 5) {
            return;
        }
        frame = bgmIndexTable[state][gameState.floorNo].frame;
        if (frame->roomNo != 2 && frame->roomNo != 0xc) {
            return;
        }
    }
    if ((u16)(key + 0x43 + 0xff00) <= 1) {
        tile = (Random() & 0xff) < 0x7f ? 0xbb : 0xb1;
        SetCellKind(tile, index, 0x4000);
        return;
    }
    if (key != 0xcb && key != 0xbe) {
        return;
    }
    tile = (Random() & 0xff) < 0x7f ? 0xc9 : 0xbf;
    SetCellKind(tile, index, 0x8000);
}

// Places the rupeemizu tile at the cell of key 0x82, chosen at random between two tiles
void random_rupeemizu_set(u16 key, u16 index) {
    u8 state;
    FRAME_INFO_ *frame;
    u16 tile;

    state = gameState.stageNo;
    if (state == 3 || state == 0) {
        if (key == 0x82) {
            tile = (Random() & 0xff) < 0x7f ? 0x81 : 0x80;
            SetCellKind(tile, index, 0x4000);
        }
        return;
    }
    if (state < 5) {
        return;
    }
    frame = bgmIndexTable[state][gameState.floorNo].frame;
    if (frame->roomNo != 2 && frame->roomNo != 1 && frame->roomNo != 8 && frame->roomNo != 9 && frame->roomNo != 0xc) {
        if (frame->roomNo != 0xb) {
            return;
        }
    }
    if (key == 0x82) {
        tile = (Random() & 0xff) < 0x7f ? 0x81 : 0x80;
        SetCellKind(tile, index, 0x4000);
    }
}

// Calls the init routine stored for the area (kind 7), if there is one
void nativeInitialize(u8 area) {
    void (*init)(u8);

    init = (void (*)(u8))GetInfoAdrs(area, 7);
    if (init != 0) {
        init(area);
    }
}

// Picks one entry of the given kind (handler index 7 in the low 5 bits) at random and marks it with the takara state:
// the picked entry keeps its kind and gets flags 0x10, every other matching entry changes to handler index 1.
void magic_takara(u8 kind) {
    u8 handler;
    TakaraEntry *entry;
    u32 count;
    int pick;
    u8 key;
    u8 i;

    key = kind << 5;
    entry = takaraEntries;
    count = i = 0;
    for (; i < 0x20; i++) {
        handler = entry->handlerIndex;
        if ((handler & 0xe0) == key && (handler & 0x1f) == 7) {
            count++;
        }
        entry++;
    }
    pick = Random() % count;
    entry = takaraEntries;
    for (i = 0; i < 0x20; i++) {
        handler = entry->handlerIndex;
        if ((handler & 0xe0) == key && (handler & 0x1f) == 7) {
            if (0 == pick) {
                entry->handlerIndex = handler & 0xe0;
                entry->flags = 0x10;
            } else {
                entry->handlerIndex = (handler & 0xe0) | 1;
            }
            pick--;
        }
        entry++;
    }
}

typedef struct CellIdList {
    u16 ids[4];
} CellIdList;

// The cell kinds of the four players' rewritten cells
static const u16 rewCellKinds[4] = {0x176, 0x177, 0x178, 0x179};
// Icon of each multi event type in the event icon graphics
static u8 multiEventIconNos[] = {0, 0, 4, 3, 0, 1, 2, 5, 7, 8, 6, 0, 7, 0, 0, 9, 10};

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

// Pairs of (stage, frame or part number) that a single player must not get
static u16 singleErrorPartPairs[] = {2, 19};
static u16 singleErrorFramePairs[] = {2, 29};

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

// FrameLoad_Select() (0x0204df84): loads the frame chosen by frame_select. Sets up the map data, the player start of
// the frame (MPlayerSet), the room and frame tables, the event lists of area 0 and the treasure list, and finally the
// extra parts when the game mode is below 5.
void FrameLoad_Select(void) {
    FRAME_INFO_ *frame;
    u32 partsFlags;
    FrameEntry *entry;

    entry = frame_select();
    frame = entry->frame;
    partsFlags = entry->flags;
    GameState_SetThemeNo();
    if (gameState.themeNo != 0) {
        CgLoad(2);
        DataLoad(0x10);
        *(u16 *)0x05000000 = 0;
        mainPaletteBuffer[0] = 0;
    }
    gameState.active = (frame->roomNo == 4) ? 1 : 0;
    areaInfoTables[0] = frame->infoRows;
    gameState.keyPartFlags = frame->keyPartFlags;
    MPlayerSet(frame);
    MultiRoomInit(frame->roomNo);
    FrameSet(frame->frameNo);
    areaOrigins[1] = 0;
    areaOrigins[0] = areaOrigins[1];
    areaOrigins[2] = frame->partPos[0] << 4;
    areaOrigins[3] = frame->partPos[1] << 4;
    if (GetInfoAdrs(0, 0) != 0) {
        MultiEventSet((u16 *)GetInfoAdrs(0, 0), 0, 0, 0);
    }
    if (GetInfoAdrs(0, 1) != 0) {
        MultiEventSet((u16 *)GetInfoAdrs(0, 1), 0, 0, 0);
    }
    if (GetInfoAdrs(0, 3) != 0) {
        takara_set((u8 *)GetInfoAdrs(0, 3), frame, 0);
    }
    if (gameState.stageNo < 5) {
        parts_set(frame, partsFlags);
    }
}

// shuffledata (0x0204e0f8): shuffles a list of ids. The list is first riffled with itself (first half interleaved with
// the second half) into triangleTable. That copy is cut into four runs (two read forwards, two backwards) which are
// written back one entry per run in a rotation chosen by Random(), until the first run is used up.
// dst, the riffle's write pointer, is reused as the second run's (backward) read pointer: with a separate variable the
// table base and that pointer swap registers (sl/r8).
void shuffledata(u16 *list, u16 count) {
    u16 *firstPart;
    u16 *secondPart;
    u16 *dst;
    u16 *runForward0;
    u16 *runForward2;
    u16 *runBackward3;
    u16 firstCount;
    u16 secondCount;
    u16 run2;
    u16 run3;
    u16 run1;
    u16 run0;
    u16 rest;
    u16 odd;

    if (count == 0) {
        return;
    }
    secondCount = count >> 1;
    odd = count & 1;
    firstCount = secondCount;
    if (odd != 0) {
        firstCount = secondCount + 1;
    }
    firstPart = list;
    secondPart = list + firstCount;
    dst = (u16 *)triangleTable;
    do {
        *dst++ = *firstPart++;
        firstCount--;
        if (secondCount != 0) {
            secondCount--;
            *dst++ = *secondPart++;
        }
    } while (firstCount != 0);
    run0 = run1 = run2 = run3 = count >> 2;
    rest = count & 3;
    if (rest != 0) {
        run0 = run0 + 1;
        if (rest > 1) {
            run1 = run0;
            if (rest > 2) {
                run2 = run0;
            }
        }
    }
    runForward0 = (u16 *)triangleTable;
    dst = runForward0 + run0 + run1 - 1; // start of run 1 (read backwards)
    runForward2 = dst + 1;
    runBackward3 = runForward0 + count - 1;
    switch (Random() & 3) {
    case 0:
        do {
            *list++ = *runForward0++;
            run0--;
            if (run1 != 0) {
                *list++ = *dst--;
                run1--;
            }
            if (run2 != 0) {
                *list++ = *runForward2++;
                run2--;
            }
            if (run3 != 0) {
                *list++ = *runBackward3--;
                run3--;
            }
        } while (run0 != 0);
        break;
    case 1:
        do {
            if (run3 != 0) {
                *list++ = *runBackward3--;
                run3--;
            }
            if (run2 != 0) {
                *list++ = *runForward2++;
                run2--;
            }
            if (run1 != 0) {
                *list++ = *dst--;
                run1--;
            }
            *list++ = *runForward0++;
            run0--;
        } while (run0 != 0);
        break;
    case 2:
        do {
            if (run2 != 0) {
                *list++ = *runForward2++;
                run2--;
            }
            *list++ = *runForward0++;
            run0--;
            if (run3 != 0) {
                *list++ = *runBackward3--;
                run3--;
            }
            if (run1 != 0) {
                *list++ = *dst--;
                run1--;
            }
        } while (run0 != 0);
        break;
    case 3:
        do {
            if (run1 != 0) {
                *list++ = *dst--;
                run1--;
            }
            if (run3 != 0) {
                *list++ = *runBackward3--;
                run3--;
            }
            *list++ = *runForward0++;
            run0--;
            if (run2 != 0) {
                *list++ = *runForward2++;
                run2--;
            }
        } while (run0 != 0);
        break;
    }
}

// srchCells (0x0204e3e0): allocates a list of width * height cell ids (count in the first halfword). Each row holds
// the ids from the start id on, and the row starts 64 - width ids further on. The list is then shuffled.
u16 *srchCells(u16 start, u16 width, u16 height) {
    u16 *list;
    u16 count;
    u16 value;
    u16 i;
    u16 *out;
    u16 k;

    count = (u16)(width * height);
    list = (u16 *)zMalloc((u16)((count + 1) << 1));
    if (list == NULL) {
        return NULL;
    }
    list[0] = count;
    out = list + 1;
    value = start;
    for (i = 0; i < height; i++) {
        for (k = 0; k < width; k++) {
            *out = value;
            out++;
            value++;
        }
        value = value + (u16)(64 - width);
    }
    shuffledata(list + 1, count);
    return list;
}

// Random set records (eight records of 0x0c bytes, RandomSetWork in game/randomset.h): GetCellsInRandomSet searches and
// fills them, RandomSetInit clears them.

// GetCellsInRandomSet (0x0204e49c): returns the random set record for (cell, w, h). A record that matches is reused;
// otherwise srchCells makes a block and it is stored in a free record. NULL when nothing can be made.
void *GetCellsInRandomSet(u16 cell, u16 w, u16 h) {
    u16 i;
    u16 j;
    u16 *cells;

    for (i = 0; i < 8; i++) {
        if (cell == randomSetWorks[i].cell && w == randomSetWorks[i].width && h == randomSetWorks[i].height) {
            return &randomSetWorks[i];
        }
    }
    cells = srchCells(cell, w, h);
    if (cells == NULL) {
        return NULL;
    }
    for (j = 0; j < 8; j++) {
        if (randomSetWorks[j].cells == NULL) {
            randomSetWorks[j].cells = cells;
            randomSetWorks[j].cell = cell;
            randomSetWorks[j].width = w;
            randomSetWorks[j].height = h;
            randomSetWorks[j].current = 0;
            return &randomSetWorks[j];
        }
    }
    zFree(cells);
    return NULL;
}

// Clears the eight random set records
void RandomSetInit(void) {
    u16 i;

    for (i = 0; i < 8; i++) {
        randomSetWorks[i].cells = NULL;
        randomSetWorks[i].cell = 0;
        randomSetWorks[i].width = 0;
        randomSetWorks[i].height = 0;
    }
}

// Data set that LoadJyouchuu loads, by stage (below 5) and by the room of the current frame
static const u16 jyouchuuLoadByStage[] = {32, 33, 31, 34, 32, 33, 32};
static const u16 jyouchuuLoadByRoom[] = {31, 32, 34, 33, 32, 32, 32, 33, 32, 33, 32, 32, 34, 33, 31};

// Loads the data of the current stage (state 5 and up use the room of the current frame)
void LoadJyouchuu(void) {
    u8 state;
    FRAME_INFO_ *frame;

    state = gameState.stageNo;
    if (state >= 5) {
        frame = bgmIndexTable[state][gameState.floorNo].frame;
        DataLoad(jyouchuuLoadByRoom[frame->roomNo]);
    } else {
        DataLoad(jyouchuuLoadByStage[state]);
    }
}

// Sets the cell of one frame block: tile offsets come from the kind table, the cell is converted to 64-cell rows
void frame_block_set(u16 x, u16 y, u16 cell, u8 kind) {
    u16 tileX;
    u16 tileY;

    tileX = y + areaOriginsY[kind * 2]; tileY = x + areaOrigins[kind * 2];
    RewCellOne(0x136, (tileY >> 4) | (tileX >> 4 << 6), cell);
}

// RandomBlockSet (0x0204e690): walks a list of byte pairs (column, row | 0x80 flag), ended by a 0xff column, and sets a
// frame block for each: the position is the cell centre ((n << 4) | 8), the cell value is 0x8000 when bit 7 of the
// row byte is set, else 0x4000.
void RandomBlockSet(const u8 *list, u8 param) {
    const u8 *entry = list;
    u8 column = *entry;
    u8 flag;
    u16 x;
    u16 y;
    u16 cell;
    if (column == 0xff) {
        return;
    }
    do {
        flag = entry[1];
        x = (column << 4) | 8;
        y = ((flag << 4) | 8) & 0x3ff;
        cell = (flag & 0x80) ? 0x8000 : 0x4000;
        frame_block_set(x, y, cell, param);
        column = *(entry += 2);
    } while (column != 0xff);
}

// Stop blocks: StopBlockInit, RegistStopBlock, sbRegistSub, StopBlockPreProcess, StopBlockManager, sbKemuriSet,
// sbGarbageCollection.

// Clears both stop block work arrays (two tables of 0x30 four-byte records, stopBlocksA and stopBlocksB)
void StopBlockInit(void) {
    MIi_CpuClear32(0, stopBlocksA, 0xc0);
    MIi_CpuClear32(0, stopBlocksB, 0xc0);
}

// RegistStopBlock (0x0204e744): registers a stop block whose key has kind 6 and low byte 0x5c (first table) or 8
// (second table, which starts 0x30 records into the first one); returns 0 when registering failed, else 1.
s32 RegistStopBlock(u16 *key, u8 kind) {
    u16 word = *key;
    u8 group = (word >> 9) & 0xf;
    u8 low = word & 0x1ff;
    if (group == 6) {
        if (low == 0x5c) {
            if (sbRegistSub(key, kind, stopBlocksA, stopBlocksB) != 0) {
                return 0;
            }
        }
        if (low == 8) {
            if (sbRegistSub(key, kind, stopBlocksA + 0x30, stopBlocksB + 0x30) != 0) {
                return 0;
            }
        }
    }
    return 1;
}

// sbRegistSub(key, kind, begin, end) (0x0204e7d4): finds the first free stop block in [begin, end) and fills it
// from the key words of the caller (cell x and y in the low 10 bits of key[2] and key[3]), the offsets of the kind
// and the flag bits. Returns 1 when a block was registered, 0 when none was free.
int sbRegistSub(u16 *key, u8 kind, STOPBLOCK_WORK_ *begin, STOPBLOCK_WORK_ *end) {
    STOPBLOCK_WORK_ *block;
    u8 keyHi;
    u8 keyLo;
    int rowBits;
    int colBits;

    keyHi = key[1] >> 8;
    keyLo = key[1] & 0xff;
    for (block = begin; block < end; block++) {
        if (block->key == 0) {
            rowBits = (u16)((key[3] & 0x3ff) + areaOriginsY[kind * 2]);
            colBits = (u16)((key[2] & 0x3ff) + areaOrigins[kind * 2]);
            block->key = (colBits >> 4) | ((rowBits >> 4) << 6);
            if (key[2] & 0xc00) {
                block->key |= (key[2] & 0xc00) << 4;
            } else {
                block->key |= GetLayer2ScreenEntry(block->key) ? 0x8000 : 0x4000;
            }
            block->key |= (kind != 0) ? 0x1000 : 0;
            block->state = keyHi;
            block->unk_03 = keyLo;
            return 1;
        }
    }
    return 0;
}

// Registers the cell of every active stop block and marks it as done
void StopBlockPreProcess(void) {
    STOPBLOCK_WORK_ *block;

    for (block = stopBlocksA; block < stopBlocksB; block++) {
        if (block->state == 0xff) {
            RewCellOne(0x136, block->key & 0xfff, block->key & 0xc000);
            block->key |= 0x2000;
        }
    }
}

// StopBlockManager() (0x0204e958): per-frame pass over the two stop block tables. A block whose first condition
// (type bits in em12_typeMasks) is met removes its cell and puffs smoke; the second condition restores the cell below
// it. Finished blocks are cleared and each table is compacted when something changed. The second table also spawns the
// actors of its entries when their condition is met.
void StopBlockManager(void) {
    STOPBLOCK_WORK_ *block;
    u32 bits;
    u8 changed = 0;
    u16 kind;

    for (block = stopBlocksA; block < stopBlocksA + 0x30; block++) {
        if (block->key == 0) {
            break;
        }
        if (!(block->key & 0x2000)) {
            bits = ParseTypeBits(block->state);
            if (block->state == 0xff || bits == (bits & em12_typeMasks[(block->key & 0x1000) >> 12])) {
                block->state = 0xff;
                RewCellOne(0x136, block->key & 0xfff, block->key & 0xc000);
                sbKemuriSet(block);
                block->key |= 0x2000;
            }
        }
        if (block->unk_03 != 0xff) {
            bits = ParseTypeBits(block->unk_03);
            if (bits == (bits & em12_typeMasks[(block->key & 0x1000) >> 12])) {
                block->unk_03 = 0xff;
                RewCellBack(block->key & 0xfff, block->key & 0xc000);
                kind = GetCellKind(block->key & 0xfff, block->key & 0xc000);
                if (kind >= 0x176 && kind <= 0x179) {
                    set5c_changeiroankyo(block->key & 0xfff, kind);
                }
                sbKemuriSet(block);
            }
            changed = 1;
            if (block->state == 0xff && block->unk_03 == 0xff) {
                block->key = 0;
            }
        }
    }
    if (changed != 0) {
        sbGarbageCollection(stopBlocksA, stopBlocksA + 0x30);
    }
    changed = 0;
    for (block = stopBlocksB; block < stopBlocksB + 0x30; block++) {
        if (block->key == 0) {
            break;
        }
        bits = ParseTypeBits(block->state);
        if (bits == (bits & em12_typeMasks[(block->key & 0x1000) >> 12])) {
            Entity *spawned = GetSetWork(8, block->state, (u8)(block->unk_03 | 0x80));
            if (spawned != NULL) {
                spawned->x.HALF.HI = ((block->key & 0x3f) << 4) | 8;
                spawned->y.HALF.HI = ((block->key & 0xfc0) >> 2) | 8;
                spawned->areaIndex = (block->key & 0x1000) >> 12;
            }
            block->key = 0;
            changed = 1;
        }
    }
    if (changed != 0) {
        sbGarbageCollection(stopBlocksB, stopBlocksB + 0x30);
    }
}

// Places the smoke (kemuri) object at the stop block's cell, in the layer bits of the key
void sbKemuriSet(STOPBLOCK_WORK_ *block) {
    Entity *e;

    e = GetSetWork(0xf, 2, 0);
    if (e == 0) {
        return;
    }
    e->x.HALF.HI = ((((u32)block->key << 26) >> 22)) | 8;
    e->y.HALF.HI = ((block->key & 0xfc0) >> 2) | 8;
    e->layer = block->key & 0xc000;
    UpdateSpriteForCollisionLayer(e);
}

// Stop block records are 4 bytes; a record with a zero key at offset 0 is free. Compacts the live records towards
// the front: the first free record from the front is filled with the last live record from the back.
void sbGarbageCollection(STOPBLOCK_WORK_ *begin, STOPBLOCK_WORK_ *end) {
    u32 *front;
    u32 *back;

    back = (u32 *)end;
    back--;
    while (*(u16 *)back == 0 && back > (u32 *)begin) {
        back--;
    }
    if ((u32 *)begin >= back) {
        return;
    }
    for (front = (u32 *)begin; front < back; front++) {
        if (*(u16 *)front == 0) {
            *front = *back;
            *back = 0;
            while (*(u16 *)back == 0 && back > front) {
                back--;
            }
        }
    }
}

// Helpers of set actor 0x5c: rewriting the cells of a colour key.
// The cell of floorPartCells with the same index is rewritten for each key
static const u16 set5c_iroankyoKeys[] = {0x176, 0x177, 0x178, 0x179};

// Rewrites the cell of every table entry whose key matches b
void set5c_changeiroankyo(u16 cell, u16 key) {
    s32 i;

    for (i = 0; i < 4; i++) {
        if (key == set5c_iroankyoKeys[i]) {
            RewCellOne(floorPartCells[i], cell, 0x4000);
        }
    }
}

// Placeholder that always reports 0
int set5c_returnZero(void) {
    return 0;
}

// The state variables of this file; mwcc orders them by size.
u8 floorUnk01;
u8 floorPartsFlags;
u16 currentPartId;
u32 iroyukaIndex;
u32 iroyukaCount;
u16 floorPartCells[4];
void *partHistory[0x20];
void *pastPartHistory[0x20];
IroyukaCellEntry iroyukaCells[0x80];
