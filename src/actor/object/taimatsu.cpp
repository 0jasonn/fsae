#include "engine/functions.h"
#include "actor/object/taimatsu.h"
#include "global.h"

// Actor taimatsu, a torch (taimatsu) puzzle: one actor holds the torch cells, the other lights six torches in turn and
// checks that the player lights their six in the same order.

void tp01_wait(Entity *e);
void tp01_init(Entity *e);
void tp01_move(Entity *e);
void tp01_check(Entity *e);
void tp00_move(Entity *e);
void taimatsu_puzzle_00(Entity *e);
void taimatsu_puzzle_01(Entity *e);

static EntityFunc taimatsu01_actions[] = {tp01_wait, tp01_init, tp01_move, tp01_check}; // indexed by e->action
// (x, y) offset of each of the 12 torches
static const u16 taimatsu_pairTable[] = {
    88,  104, 88,  152, 136, 104, 136, 152,
    184, 104, 184, 152, 248, 104, 248, 152,
    296, 104, 296, 152, 344, 104, 344, 152,
};
static EntityFunc taimatsu00_actions[] = {tp00_init, tp00_wait, tp00_move}; // indexed by e->action
static EntityFunc set1c_typeActions[] = {taimatsu_puzzle_00, taimatsu_puzzle_01}; // indexed by e->type

// Set object 0x1c: runs the torch puzzle of e->type (taimatsu_puzzle_00 or _01).
void Set1c(Entity *e) {
    set1c_typeActions[e->type](e);
}

// Runs the handler of the current action of the actor that holds the torch cells.
void taimatsu_puzzle_00(Entity *e) {
    taimatsu00_actions[e->action](e);
}

// tp00_init, 0x02059694: packs the 12 torch positions (the area offset plus the table pair, in cells) into the actor's
// word list and links the child object created for the puzzle.
void tp00_init(Entity *e) {
    Entity *child;
    u8 i;
    for (i = 0; i < 12; i++) {
        s32 xSum = ((AreaOffset *)areaOrigins)[e->areaIndex].x + taimatsu_pairTable[i * 2];
        s32 ySum = ((AreaOffset *)areaOrigins)[e->areaIndex].y + taimatsu_pairTable[i * 2 + 1];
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

// Goes back to tp00_wait once bits 0 and 1 of the area mask are no longer both set.
void tp00_move(Entity *e) {
    if ((em12_typeMasks[e->areaIndex] & 3) != 3) {
        e->action--;
    }
}

// Runs the handler of the current action of the actor that shows the order and checks the answer.
void taimatsu_puzzle_01(Entity *e) {
    taimatsu01_actions[e->action](e);
}

// Waits to be started; removes itself once the area mask says the puzzle is over.
void tp01_wait(Entity *e) {
    u32 flags;

    flags = em12_typeMasks[e->areaIndex];
    if (((flags & 0x14) == 0x14) || (flags & 0x40)) {
        PutObjWork(e);
    }
}

// Starts showing the order, one torch every 60 frames.
void tp01_init(Entity *e) {
    e->timer = 0x3c;
    e->subtimer = 0;
    e->action++;
}

// Lights the next of the six example torches. After the last goes on to tp01_check, or fails the try when the player
// has already lit one.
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

// Checks each newly lit torch against the order: a wrong one fails the try, all six right set bit 3 of the area mask.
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

// Shuffles the order of the torches; each example torch keeps its partner.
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

// Returns how many of the player's six torches are lit and keeps which in type2.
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

// Puts out all twelve torches.
void taimatsu_clear(Entity *e) {
    u8 i;

    for (i = 0; i < 12; i++) {
        RewCell(0x10d, VTP00(e)->packed[i], e->layer);
    }
}
