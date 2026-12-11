#include "engine/functions.h"
#include "actor/object/taimatsu.h"
#include "global.h"

// Taimatsu puzzle actor (module taimatsu). Address -> name:
//   0x02059678 taimatsu_puzzle_00 (original name)
//   0x02059694 tp00_init
//   0x02059730 tp00_wait
//   0x02059804 tp00_move (original name)
//   0x0205982c taimatsu_puzzle_01 (original name)
//   0x02059848 tp01_wait (original name)
//   0x02059878 tp01_init (original name)
//   0x02059898 tp01_move (original name)
//   0x02059950 tp01_check (original name)
//   0x02059a28 make_question (original name)
//   0x02059a74 taimatsu_count (original name)
//   0x02059ae8 taimatsu_clear (original name)

void taimatsu_puzzle_00(Entity *e) {
    taimatsu00_actions[e->action](e);
}

typedef struct AreaOffset {
    u16 x;
    u16 y;
} AreaOffset;

// tp00_init, 0x02059694: packs the 12 torch positions (the area offset plus the table pair, in cells) into the actor's
// word list and links the child object created for the puzzle.
void tp00_init(Entity *e) {
    Entity *child;
    u8 i;
    for (i = 0; i < 12; i++) {
        s32 xSum = ((AreaOffset *)data_0213492c)[e->areaIndex].x + taimatsu_pairTable[i * 2];
        s32 ySum = ((AreaOffset *)data_0213492c)[e->areaIndex].y + taimatsu_pairTable[i * 2 + 1];
        VTP00(e)->packed[i] = (xSum >> 4) | ((ySum >> 4) << 6);
    }
    child = GetChildWork(e, 1, 0);
    if (child != NULL) {
        e->contactedEntity = child;
        child->contactedEntity = e;
    }
    e->action++;
}

// tp00_wait, 0x02059730: reads the area flag word. Both lit/state bits set (0x14) removes the object; with the 0x8 request
// bit it consumes one of the three flag bits (0x10, 0x20, 0x40) per request; once the two low bits are both set it
// clears 0x4, resets the puzzle and goes to the next action.
void tp00_wait(Entity *e) {
    u32 flags = em12_typeMasks[e->areaIndex];
    if ((flags & 0x14) == 0x14) {
        PutObjWork(e);
        return;
    }
    if (flags & 0x8) {
        if (!(flags & 0x10)) {
            em12_typeMasks[e->areaIndex] |= 0x10;
        } else if (!(flags & 0x20)) {
            em12_typeMasks[e->areaIndex] |= 0x20;
        } else if (!(flags & 0x40)) {
            em12_typeMasks[e->areaIndex] |= 0x40;
            PutObjWork(e);
            return;
        }
        em12_typeMasks[e->areaIndex] &= ~0x8;
    }
    if ((flags & 3) != 3) {
        return;
    }
    em12_typeMasks[e->areaIndex] &= ~0x4;
    taimatsu_clear(e);
    make_question(e);
    e->contactedEntity->action = 1;
    e->action++;
}

void tp00_move(Entity *e) {
    if ((em12_typeMasks[e->areaIndex] & 3) != 3) {
        e->action--;
    }
}

void taimatsu_puzzle_01(Entity *e) {
    taimatsu01_actions[e->action](e);
}

void tp01_wait(Entity *e) {
    u32 flags;

    flags = em12_typeMasks[e->areaIndex];
    if (((flags & 0x14) == 0x14) || (flags & 0x40)) {
        PutObjWork(e);
    }
}

void tp01_init(Entity *e) {
    e->timer = 0x3c;
    e->subtimer = 0;
    e->action++;
}

void tp01_move(Entity *e) {
    e->timer--;
    if (e->timer != 0) {
        return;
    }
    e->timer = 0x3c;
    SoundReq(0x2a);
    RewCell(0x10e, VTP00(e->contactedEntity)->packed[e->subtimer], e->layer);
    e->subtimer++;
    if (e->subtimer < 6) {
        return;
    }
    e->timer = taimatsu_count(e);
    if (e->timer == 0) {
        e->action++;
        return;
    }
    SoundReq(3);
    em12_typeMasks[e->areaIndex] |= 4;
    taimatsu_clear(e);
    e->action = 0;
}

void tp01_check(Entity *e) {
    u8 count;
    u16 *table;

    count = taimatsu_count(e);
    if (count != e->timer) {
        table = (u16 *)e->contactedEntity->unk_6c;
        while (e->timer != count) {
            if (GetCellKind(table[e->timer], e->layer) == 0x10e) {
                SoundReq(9);
                e->timer++;
            } else {
                SoundReq(3);
                em12_typeMasks[e->areaIndex] |= 4;
                taimatsu_clear(e->contactedEntity);
                e->action = 0;
                return;
            }
        }
    }
    if (e->timer == 6) {
        SoundReq(0x10);
        em12_typeMasks[e->areaIndex] |= 8;
        e->action = 0;
    }
}

void make_question(Entity *e) {
    u32 i;
    u32 j;
    u16 tmp;

    i = 5;
    do {
        j = Random() % (u32)i;
        tmp = VTP00(e)->packed[i];
        VTP00(e)->packed[i] = VTP00(e)->packed[j];
        VTP00(e)->packed[j] = tmp;
        tmp = VTP00(e)->packed[i + 6];
        VTP00(e)->packed[i + 6] = VTP00(e)->packed[j + 6];
        VTP00(e)->packed[j + 6] = tmp;
        i--;
    } while (i != 0);
}

u8 taimatsu_count(Entity *e) {
    u16 *table;
    u8 count;
    u8 i;

    count = 0;
    e->type2 = 0;
    table = (u16 *)e->contactedEntity->unk_6c;
    for (i = 0; i < 6; i++) {
        if (GetCellKind(table[i], e->layer) == 0x10e) {
            e->type2 |= 1 << i;
            count++;
        }
    }
    return count;
}

void taimatsu_clear(Entity *e) {
    u8 i;

    for (i = 0; i < 12; i++) {
        RewCell(0x10d, VTP00(e)->packed[i], e->layer);
    }
}
