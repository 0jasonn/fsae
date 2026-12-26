#include "engine/functions.h"
#include "ui/stagesel_common.h"
#include "engine/player.h"
#include "global.h"
#include "actor/object/setspawn.h"
#include "actor/object/setwork.h"

// takara.cpp: 0x0207bcd4 .. 0x0207c228, 12 functions. Address -> name:
//   0x0207bcd4 takara_resetFlags, 0x0207bd00 TakaraOpen, 0x0207bde0 set_takara2, 0x0207bff8 takara_setFromWork,
//   0x0207c014 takara_spawnRandom, 0x0207c040 takara_setWithFlag, 0x0207c0c8 takara_nop,
//   0x0207c0cc takara_spawnRandom2, 0x0207c0f8 takara_setWithFlagB, 0x0207c180 takara_spawnChance,
//   0x0207c1e0 takara_setKind15, 0x0207c1fc GetRandomTakara

// Treasure chest module. Address -> name (dsd names without an original name):
//   0x0207bcd4 takara_resetFlags

// takara_resetFlags, 0x0207bcd4. Clears the opened-chest flags and the 0x80-byte chest table.
void takara_resetFlags(void) {
    takara_openedBits = 0;
    OSi_CpuClear32(0xffffffff, takaraEntries, 0x80);
}

// TakaraOpen, 0x0207bd00. Opens the chest with this id: the first time, plays the sound, sets its flag, runs the
// handler of its table entry and, if the cell reports the expected state, rewrites the cell.
void TakaraOpen(Entity *e, u16 id, u16 key) {
    u8 index = 0;
    TakaraEntry *entry = takaraEntries;
    do {
        if (entry->id == id) {
            break;
        }
        index = index + 1;
        entry++;
    } while (index < 0x20);
    if (entry == &takaraEntries[0x20]) {
        return;
    }
    if ((takara_openedBits & flagBits[index]) != 0) {
        return;
    }
    SoundReq(0x21);
    takara_openedBits = takara_openedBits | flagBits[index];
    GetCellKind(id, key);
    takara_openHandlers[entry->handlerIndex & 0x1f](entry, e, id);
    if (GetCellKind(id, key) != 0x107) {
        return;
    }
    RewCell(0x108, id, key);
}

extern const u8 takara_kindRecords[][4]; // chest record table: set kind, set id, set type, value written to +0x7e
extern const u8 takara_kind11Record[4];   // record of kind 0x11 (first choice)
extern const u8 takara_kind11AltRecord[4];   // record of kind 0x11 (second choice)
extern u32 data_0212c54c;           // the one existing kind 0x0f chest (0 when none)
void haneSet(Entity *e);

// set_takara2 (0x0207bde0): places the chest of the given kind at the cell encoded in value (row in bits 6-11, column
// in bits 0-5). Kind 0x0e is a hane-set object, 0x0f the single special chest, 0x11 picks one of two records at random;
// every other kind spawns the set work of its record.
void set_takara2(u8 kind, u16 value, Entity *e) {
    const u8 *record = takara_kindRecords[kind];
    Entity *obj;
    u32 roll;

    switch (kind) {
    case 0xe:
        obj = GetObjWork();
        if (obj == NULL) {
            return;
        }
        obj->objKind = 8;
        obj->objId = 4;
        obj->type = 0xfe;
        obj->x.HALF.HI = ((value & 0x3f) << 4) | 8;
        obj->y.HALF.HI = ((value & 0xfc0) >> 2) | 8;
        RegistObjWork(2, obj);
        ResolveCollisionLayer(obj);
        if ((e->layer & 0x4000) && (obj->layer & 0x8000)) {
            if (GetCellKind(((e->x.HALF.HI >> 4) | ((e->y.HALF.HI >> 4) << 6)), 0x8000) != 0) {
                obj->layer = obj->layer & 0x7fff;
                obj->layer = obj->layer | 0x4000;
            }
        }
        haneSet(obj);
        return;
    case 0xf:
        if (data_0212c54c != 0) {
            return;
        }
        obj = GetObjWork();
        if (obj == NULL) {
            return;
        }
        obj->objKind = 6;
        obj->objId = 0x3d;
        obj->x.HALF.HI = ((value & 0x3f) << 4) | 8;
        obj->y.HALF.HI = ((value & 0xfc0) >> 2) | 8;
        RegistObjWork(2, obj);
        data_0212c54c = (u32)obj;
        return;
    case 0x11:
        roll = Random();
        record = takara_kind11Record;
        if (Set_Kind11Threshold[gameState.stageNo] < (roll & 0x1f)) {
            record = takara_kind11AltRecord;
        }
        break;
    }
    obj = GetSetWork(record[0], record[1], record[2]);
    if (obj == NULL) {
        return;
    }
    obj->contactedEntity = e;
    obj->x.HALF.HI = ((value & 0x3f) << 4) | 8;
    obj->y.HALF.HI = ((value & 0xfc0) >> 2) | 8;
    *(u16 *)((u8 *)obj + 0x7e) = record[3];
    if (record[0] == 0xb) {
        playerWork[e->type].state = 8;
        playerWork[e->type].stateTimer = 0;
    }
    ResolveCollisionLayer(obj);
}

// Treasure chest module. Address -> name (dsd names without an original name):
//   0x0207bff8 takara_setFromWork, 0x0207c014 takara_spawnRandom

// takara_setFromWork, 0x0207bff8. Calls set_takara2 with the kind stored in the first work's byte 3.
void takara_setFromWork(Entity *work, Entity *target, u16 value) {
    set_takara2(((u8 *)work)[3], value, target);
}

// takara_spawnRandom, 0x0207c014. Picks a random chest kind for the type of e and sets it up.
void takara_spawnRandom(int unused, Entity *e, u16 value) {
    u8 kind = GetRandomTakara(takara_kindLists, e->type);
    set_takara2(kind, value, e);
}

// Treasure chest module, flagged spawn (first random table). Address -> name (dsd name without an original name):
//   0x0207c040 takara_setWithFlag
// A chest whose flag bit (table entry byte 2, bits 5-7, minus one) is set in gameState.unk_49[3] (chest flags, +0x4c)
// becomes kind 0x10 and the bit is cleared; otherwise a random kind is picked from the table.
// Needs #pragma opt_propagation off (found by bf.py): without it the shift operands of 1 << bit come out swapped.
#pragma opt_propagation off
void takara_setWithFlag(TakaraEntry *entry, Entity *e, u16 value) {
    u8 bit = (entry->handlerIndex >> 5 & 7) - 1;
    u8 mask = 1 << bit;

    if (gameState.unk_49[3] & mask) {
        set_takara2(0x10, value, e);
        gameState.unk_49[3] &= ~mask;
    } else {
        u8 kind = GetRandomTakara(takara_kindListsFlag, e->type);
        set_takara2(kind, value, e);
    }
}

// Treasure chest module. Address -> name (dsd names without an original name):
//   0x0207c0c8 takara_nop, 0x0207c0cc takara_spawnRandom2

// takara_nop, 0x0207c0c8. Does nothing (placeholder action).
void takara_nop(void) {
}

// takara_spawnRandom2, 0x0207c0cc. Like takara_spawnRandom, with the second random table.
void takara_spawnRandom2(int unused, Entity *e, u16 value) {
    u8 kind = GetRandomTakara(takara_kindLists2, e->type);
    set_takara2(kind, value, e);
}

// Treasure chest module, flagged spawn (second random table). Address -> name (dsd name without an original name):
//   0x0207c0f8 takara_setWithFlagB
// A chest whose flag bit (table entry byte 2, bits 5-7, minus one) is set in gameState.unk_49[3] (chest flags, +0x4c)
// becomes kind 0x10 and the bit is cleared; otherwise a random kind is picked from the table.
// Needs #pragma opt_propagation off (found by bf.py): without it the shift operands of 1 << bit come out swapped.
#pragma opt_propagation off
void takara_setWithFlagB(TakaraEntry *entry, Entity *e, u16 value) {
    u8 bit = (entry->handlerIndex >> 5 & 7) - 1;
    u8 mask = 1 << bit;

    if (gameState.unk_49[3] & mask) {
        set_takara2(0x10, value, e);
        gameState.unk_49[3] &= ~mask;
    } else {
        u8 kind = GetRandomTakara(takara_kindLists2, e->type);
        set_takara2(kind, value, e);
    }
}

// Treasure chest module. Address -> name (dsd names without an original name):
//   0x0207c180 takara_spawnChance, 0x0207c1e0 takara_setKind15

// takara_spawnChance, 0x0207c180. Opens the kind 0x0f chest with a random chance while data_0212c54c is zero;
// otherwise picks a random kind.
void takara_spawnChance(int unused, Entity *e, u16 value) {
    if (data_0212c54c == 0 && (Random() & 1) != 0) {
        set_takara2(0xf, value, e);
        return;
    }
    {
        u8 kind = GetRandomTakara(takara_kindLists, e->type);
        set_takara2(kind, value, e);
    }
}

// takara_setKind15, 0x0207c1e0. Sets the chest of kind 0x0f.
void takara_setKind15(int unused, Entity *e, u16 value) {
    set_takara2(0xf, value, e);
}

// GetRandomTakara, 0x0207c1fc. Random entry of the table list[gameState.itemLevel[type]].
u8 GetRandomTakara(u8 **list, u8 type) {
    return list[gameState.itemLevel[type]][Random() & 0x1f];
}
