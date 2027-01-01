#include "engine/functions.h"
#include "global.h"
#include "actor/object/set40.h"
#include "actor/object/object_handlers.h"

// Actor set4d: sets and clears area mask bits according to the values that the set40 handles put in set40Slots.

typedef struct Vars_Set4d {
    /* 00 */ u8 unk_00[0x60];
    /* 60 */ const u16 *info; // GetInfoAdrs(areaIndex, type): records of key, low, high ended by 0xffff
} Vars_Set4d;

void set4d_init(Entity *e);
void set4d_move(Entity *e);

static EntityFunc set4d_states[] = {set4d_init, set4d_move}; // indexed by e->action

// Runs the handler of the current action.
void Set4d(Entity *e) {
    set4d_states[e->action](e);
}

// Looks up the list of records for this area and type.
void set4d_init(Entity *e) {
    VARS(Vars_Set4d, e)->info = (const u16 *)GetInfoAdrs(e->areaIndex, e->type);
    e->action = e->action + 1;
}

// Every record gives a slot, a mask bit and a range of values (high == 0: no upper limit). Sets the area's mask bit
// while the slot value is in the range and clears it while the value is below; above the range it is left as it is.
void set4d_move(Entity *e) {
    const u16 *rec;
    u16 key;
    u16 threshold;
    u16 low;
    u16 high;
    u32 mask;

    rec = VARS(Vars_Set4d, e)->info;
    do {
        key = *rec++;
        threshold = set40Slots[key & 0xf];
        mask = flagBits[(key >> 8) & 0x1f];
        low = *rec++;
        high = *rec++;
        if (threshold >= low) {
            if (threshold <= high || high == 0) {
                em12_typeMasks[e->areaIndex] |= mask;
            }
        } else {
            em12_typeMasks[e->areaIndex] &= ~mask;
        }
    } while (*rec != 0xffff);
}
