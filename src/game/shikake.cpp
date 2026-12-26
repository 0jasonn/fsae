#include "engine/functions.h"
#include "global.h"
#include "game/shikake.h"
#include "engine/player.h"
#include "game/map.h"
#include "actor/enemy/delprt.h"

// Switch-block helpers (module shikake). Original names from the debug build.
//   ShikakeMove

// Runs the big-block and other-kind handlers over the 8-byte records of shikakeRecords, then clears both counts.
void ShikakeMove(void) {
    u16 i;
    u8 *record;

    record = (u8 *)shikakeRecords;
    for (i = 0; i < (s32)shikakeRecordCount; i++, record += 8) {
        switch (*(u32 *)record >> 24) {
        case 1:
            shikake_bigblock((u32 *)record);
            break;
        case 2:
            shikake_slideblock((u32 *)record);
            break;
        }
    }
    shikakeRecordCount = 0;
    shikakeWorkCount = 0;
}

// Request check of the switch-block records: a request in state 1 is refused (returns 0) while another record of the same
// key and type exists; any other state is always accepted.
BOOL shikake_req_check(SHIKAKEWORK *req) {
    SHIKAKEWORK *record;
    u8 i;

    if (1 != req->partsNeeded) {
        return 1;
    }
    record = shikakeWorks;
    for (i = 0; i < shikakeWorkCount; i++, record++) {
        if (req->key == record->key && req->shape != record->shape && req->partsArrived == record->partsArrived) {
            return 0;
        }
    }
    return 1;
}

// Switch-block helpers (module shikake), second unit. Original names from the debug build.
//   shikake_playercheck

// Returns 0 as soon as one of the four attached objects of kind 1 fails func_020860dc; 1 otherwise.
BOOL shikake_playercheck(SHIKAKEWORK *req) {
    u8 i;
    Entity *obj;

    for (i = 0; i < 4; i++) {
        obj = req->objs[i];
        if (obj != NULL && obj->objKind == 1) {
            if (func_020860dc(obj) == 0) {
                return 0;
            }
        }
    }
    return 1;
}

// The block object keeps the kind of its cell in the word at 0x60
typedef struct ShikakeBlockVars {
    /* 00 */ u8 unk_00[0x60];
    /* 60 */ u32 cellKind;
} ShikakeBlockVars;

#define CELL_AT(p) func_02083e68(*(p), part->layer)

// Big (multi-cell) switch block: finds the extent of the block in the map, registers the cell with the record table and
// makes the moving block object once all of its parts have reported in.
void shikake_bigblock(u32 *record) {
    Entity *part;
    int buf;
    u16 *p;
    u8 kind;
    u16 cell;
    u8 count;
    u16 layer;
    u8 dir;
    u8 *attr;
    u16 i;
    SHIKAKEWORK *rec;
    Entity *block;
    u8 found;
    u8 zero;
    u16 cellKind;

    kind = 0;
    layer = record[0] & 0xc000;
    dir = (record[0] >> 16) & 7;
    cell = record[0] & 0xfff;
    part = (Entity *)record[1];
    buf = GetBgBuffAdrs(layer);
    p = (u16 *)(buf + 4) + cell;
    switch (dir >> 1) {
    case 0:
        if (CELL_AT(p) != 0x141) {
            p--;
            if (CELL_AT(p) != 0x141) {
                p--;
                if (CELL_AT(p) != 0x141) {
                    p--;
                }
            }
        }
        count = 1;
        p -= 64;
        if (CELL_AT(p) == 0x145) {
            p -= 64;
            count++;
            if (CELL_AT(p) == 0x145) {
                count++;
                p -= 64;
            }
        }
        cell = (u16)(((u32)p - (buf + 4)) >> 1);
        cellKind = GetCellKind(cell, layer);
        if (cellKind != 0x13b && cellKind != 0x13a) {
            return;
        }
        attr = (u8 *)(buf + 4 + 0x2000) + (cell - 0x40);
        for (i = 0; i <= count; i++, attr += 1) {
            if (*attr != 0) {
                return;
            }
        }
        kind = 1;
        break;
    case 1:
        if (CELL_AT(p) != 0x141) {
            p += 64;
            if (CELL_AT(p) != 0x141) {
                p += 64;
                if (CELL_AT(p) != 0x141) {
                    p += 64;
                }
            }
        }
        count = 1;
        p -= 64;
        if (CELL_AT(p) == 0x145) {
            p -= 64;
            count++;
            if (CELL_AT(p) == 0x145) {
                count++;
                p -= 64;
            }
        }
        cell = (u16)(((u32)p - (buf + 4)) >> 1);
        cellKind = GetCellKind(cell, layer);
        if (cellKind != 0x13e && cellKind != 0x13a) {
            return;
        }
        attr = (u8 *)(buf + 4 + 0x2000) + (cell + (count + 1));
        for (i = 0; i <= count; i++, attr += 0x40) {
            if (*attr != 0) {
                return;
            }
        }
        kind = 2;
        break;
    case 2:
        if (CELL_AT(p) != 0x140) {
            p++;
            if (CELL_AT(p) != 0x140) {
                p++;
                if (CELL_AT(p) != 0x140) {
                    p++;
                }
            }
        }
        count = 1;
        p--;
        if (CELL_AT(p) == 0x143) {
            count++;
            p--;
            if (CELL_AT(p) == 0x143) {
                count++;
                p--;
            }
        }
        cell = (u16)(((u32)p - (buf + 4)) >> 1);
        cellKind = GetCellKind(cell, layer);
        if (cellKind != 0x13c && cellKind != 0x13a) {
            return;
        }
        attr = (u8 *)(buf + 4 + 0x2000) + (cell + ((count + 1) << 6));
        for (i = 0; i <= count; i++, attr += 1) {
            if (*attr != 0) {
                return;
            }
        }
        kind = 3;
        break;
    case 3:
        if (CELL_AT(p) != 0x140) {
            p -= 64;
            if (CELL_AT(p) != 0x140) {
                p -= 64;
                if (CELL_AT(p) != 0x140) {
                    p -= 64;
                }
            }
        }
        count = 1;
        p--;
        if (CELL_AT(p) == 0x143) {
            count++;
            p--;
            if (CELL_AT(p) == 0x143) {
                count++;
                p--;
            }
        }
        cell = (u16)(((u32)p - (buf + 4)) >> 1);
        cellKind = GetCellKind(cell, layer);
        if (cellKind != 0x13d && cellKind != 0x13a) {
            return;
        }
        attr = (u8 *)(buf + 4 + 0x2000) + (cell - 1);
        for (i = 0; i <= count; i++, attr += 0x40) {
            if (*attr != 0) {
                return;
            }
        }
        kind = 4;
        break;
    }
    found = 0;
    rec = shikakeWorks;
    for (i = 0; i < shikakeWorkCount; i++, rec++) {
        if (kind == rec->shape && cell == rec->key) {
            found = 1;
            break;
        }
    }
    zero = 0;
    if (found) {
        if (rec->objs[1] == NULL) {
            rec->objs[1] = part;
        } else if (rec->objs[2] == NULL) {
            rec->objs[2] = part;
        } else if (rec->objs[3] == NULL) {
            rec->objs[3] = part;
        }
        rec->partsArrived++;
        if (rec->partsNeeded != rec->partsArrived) {
            return;
        }
        if (!shikake_req_check(rec)) {
            return;
        }
        if (!shikake_playercheck(rec)) {
            return;
        }
        block = GetObjWork();
        if (block == NULL) {
            return;
        }
        block->objKind = 6;
        block->objId = 7;
        block->type = count;
        block->direction = dir << 2;
        block->x.HALF.HI = ((cell & 0x3f) << 4) + 8;
        block->y.HALF.HI = ((cell & 0xfc0) >> 2) + 8;
        block->layer = layer;
        VARS(ShikakeBlockVars, block)->cellKind = GetCellKind(cell, layer);
        RegistObjWork(6, block);
        for (i = 0; i < 4; i++) {
            part = rec->objs[i];
            if (part != NULL && part->objKind == 1) {
                PlayerData *pl = &playerWork[part->type];
                pl->pushTimer = 0xa1;
                pl->state = 5;
                pl->statusFlags |= 1;
                part->x.HALF.LO = 0;
                part->y.HALF.LO = 0;
                part->direction = (u8)(dir << 2);
            }
        }
    } else if (shikakeWorkCount < 8) {
        rec = &shikakeWorks[shikakeWorkCount++];
        rec->shape = kind;
        rec->pushDir = dir;
        rec->partsNeeded = count;
        rec->partsArrived = zero;
        rec->layer = layer;
        rec->key = cell;
        rec->objs[0] = part;
        rec->objs[1] = (Entity *)zero;
        rec->objs[2] = (Entity *)zero;
        rec->objs[3] = (Entity *)zero;
    }
}

#define CELL_KIND() GetCellKind(cell, layer)

// Block of cells that slides on its own (types 0x27 to 0x29 of the cell class): looks for the origin cell of the block
// from the hit cell, registers it with the record table and makes the sliding block object once every part has reported.
// The name shikake_slideblock is provisional.
void shikake_slideblock(u32 *record) {
    u8 dir;
    u8 count;
    u8 kind;
    u16 cell;
    u16 layer;
    Entity *part;
    u16 i;
    SHIKAKEWORK *rec;
    Entity *block;
    u8 found;
    u8 zero;
    int cellClass;

    cell = record[0] & 0xfff;
    part = (Entity *)record[1];
    dir = (record[0] >> 16) & 6;
    layer = record[0] & 0xc000;
    kind = 0;
    cellClass = GetActTile(cell, layer);
    switch (cellClass) {
    case 0x27:
        count = 1;
        switch (dir >> 1) {
        case 0:
            cell = cell - 0x40;
            if (CELL_KIND() != 0xea) {
                cell = cell - 1;
            }
            kind = 5;
            break;
        case 1:
            if (CELL_KIND() != 0xea) {
                cell = cell - 0x40;
            }
            kind = 6;
            break;
        case 2:
            if (CELL_KIND() != 0xea) {
                cell = cell - 1;
            }
            kind = 7;
            break;
        case 3:
            cell = cell - 1;
            if (CELL_KIND() != 0xea) {
                cell = cell - 0x40;
            }
            kind = 8;
            break;
        }
        break;
    case 0x28:
        count = 2;
        switch (dir >> 1) {
        case 0:
            cell = cell - 0x80;
            if (CELL_KIND() != 0xee) {
                cell = cell - 1;
                if (CELL_KIND() != 0xee) {
                    cell = cell - 1;
                }
            }
            kind = 5;
            break;
        case 1:
            if (CELL_KIND() != 0xee) {
                cell = cell - 0x40;
                if (CELL_KIND() != 0xee) {
                    cell = cell - 0x40;
                }
            }
            kind = 6;
            break;
        case 2:
            if (CELL_KIND() != 0xee) {
                cell = cell - 1;
                if (CELL_KIND() != 0xee) {
                    cell = cell - 1;
                }
            }
            kind = 7;
            break;
        case 3:
            cell = cell - 2;
            if (CELL_KIND() != 0xee) {
                cell = cell - 0x40;
                if (CELL_KIND() != 0xee) {
                    cell = cell - 0x40;
                }
                if (CELL_KIND() != 0xee) {
                    cell = cell - 0x40;
                }
            }
            kind = 8;
            break;
        }
        break;
    case 0x29:
        count = 3;
        switch (dir >> 1) {
        case 0:
            cell = cell - 0xc0;
            if (CELL_KIND() != 0xf7) {
                cell = cell - 1;
                if (CELL_KIND() != 0xf7) {
                    cell = cell - 1;
                    if (CELL_KIND() != 0xf7) {
                        cell = cell - 1;
                    }
                }
            }
            kind = 5;
            break;
        case 1:
            if (CELL_KIND() != 0xf7) {
                cell = cell - 0x40;
                if (CELL_KIND() != 0xf7) {
                    cell = cell - 0x40;
                    if (CELL_KIND() != 0xf7) {
                        cell = cell - 0x40;
                    }
                }
            }
            kind = 6;
            break;
        case 2:
            if (CELL_KIND() != 0xf7) {
                cell = cell - 1;
                if (CELL_KIND() != 0xf7) {
                    cell = cell - 1;
                    if (CELL_KIND() != 0xf7) {
                        cell = cell - 1;
                    }
                }
            }
            kind = 7;
            break;
        case 3:
            cell = cell - 3;
            if (CELL_KIND() != 0xf7) {
                cell = cell - 0x40;
                if (CELL_KIND() != 0xf7) {
                    cell = cell - 0x40;
                    if (CELL_KIND() != 0xf7) {
                        cell = cell - 0x40;
                    }
                }
            }
            kind = 8;
            break;
        }
        break;
    }
    found = 0;
    rec = shikakeWorks;
    for (i = 0; i < shikakeWorkCount; i++, rec++) {
        if (kind == rec->shape && cell == rec->key) {
            found = 1;
            break;
        }
    }
    zero = 0;
    if (found) {
        if (rec->objs[1] == NULL) {
            rec->objs[1] = part;
        } else if (rec->objs[2] == NULL) {
            rec->objs[2] = part;
        } else if (rec->objs[3] == NULL) {
            rec->objs[3] = part;
        }
        rec->partsArrived++;
        if (rec->partsNeeded != rec->partsArrived) {
            return;
        }
        if (!shikake_req_check(rec)) {
            return;
        }
        if (!shikake_playercheck(rec)) {
            return;
        }
        block = GetObjWork();
        if (block == NULL) {
            return;
        }
        block->objKind = 6;
        block->objId = 0x33;
        block->type = count - 1;
        block->direction = dir << 2;
        block->x.HALF.HI = ((cell & 0x3f) << 4) + 8;
        block->y.HALF.HI = ((cell & 0xfc0) >> 2) + 8;
        block->layer = layer;
        RegistObjWork(6, block);
        for (i = 0; i < 4; i++) {
            part = rec->objs[i];
            if (part != NULL && part->objKind == 1) {
                PlayerData *pl;
                part->child = block;
                pl = &playerWork[part->type];
                pl->state = 0xc;
                pl->stateTimer = (u8)(count - 1);
                pl->stateParam = 0;
                pl->statusFlags |= 1;
                block->timer |= (u8)flagBits[part->type];
            }
        }
    } else if (shikakeWorkCount < 8) {
        rec = &shikakeWorks[shikakeWorkCount++];
        rec->shape = kind;
        rec->pushDir = dir;
        rec->partsNeeded = count;
        rec->partsArrived = zero;
        rec->layer = layer;
        rec->key = cell;
        rec->objs[0] = part;
        rec->objs[1] = (Entity *)zero;
        rec->objs[2] = (Entity *)zero;
        rec->objs[3] = (Entity *)zero;
    }
}

// Switch-block module, third unit. Original names from the debug build.
//   ShikakeInit

// Clears both record counts.
void ShikakeInit(void) {
    shikakeRecordCount = 0;
    shikakeWorkCount = 0;
}
