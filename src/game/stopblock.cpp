#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "game/stopblock.h"
#include "actor/enemy/em12.h"
#include "game/stopblock_4.h"
#include "game/cellcommon.h"
#include "actor/enemy/rewcell_one.h"
#include "engine/em12_type_masks.h"

// Stop blocks: StopBlockInit, RegistStopBlock, sbRegistSub, StopBlockPreProcess, StopBlockManager, sbKemuriSet,
// sbGarbageCollection.

// Clears both stop block work arrays (two tables of 0x30 four-byte records, data_02134f30 and data_02134ff0)
void StopBlockInit(void) {
    OSi_CpuClear32(0, data_02134f30, 0xc0);
    OSi_CpuClear32(0, data_02134ff0, 0xc0);
}

// RegistStopBlock (0x0204e744): registers a stop block whose key has kind 6 and low byte 0x5c (first table) or 8
// (second table, which starts 0x30 records into the first one); returns 0 when registering failed, else 1.
int RegistStopBlock(u16 *key, u8 kind) {
    u16 word = *key;
    u8 group = (word >> 9) & 0xf;
    u8 low = word & 0x1ff;
    if (group == 6) {
        if (low == 0x5c) {
            if (sbRegistSub(key, kind, data_02134f30, data_02134ff0) != 0) {
                return 0;
            }
        }
        if (low == 8) {
            if (sbRegistSub(key, kind, data_02134f30 + 0x30, data_02134ff0 + 0x30) != 0) {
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
                block->key |= func_0208af18(block->key) ? 0x8000 : 0x4000;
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

    for (block = data_02134f30; block < data_02134ff0; block++) {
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

    for (block = data_02134f30; block < data_02134f30 + 0x30; block++) {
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
        sbGarbageCollection(data_02134f30, data_02134f30 + 0x30);
    }
    changed = 0;
    for (block = data_02134ff0; block < data_02134ff0 + 0x30; block++) {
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
        sbGarbageCollection(data_02134ff0, data_02134ff0 + 0x30);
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

// 0x0204ec38 sbGarbageCollection (original name)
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
