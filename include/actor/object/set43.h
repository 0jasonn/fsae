#ifndef ACTOR_OBJECT_SET43_H
#define ACTOR_OBJECT_SET43_H

#include "engine/functions.h"

// Actor fields of the Set43 family (file-local overlay, offsets from the original code).
typedef struct Vars_Set43 {
    /* 00 */ u8 unk_00[0x60];
    /* 60 */ u32 typeBits;      // ParseTypeBits(type2), tested against em12_typeMasks[areaIndex] (set while type bit 3 is set)
    /* 64 */ u16 waitCounter;   // counts down in set43_kasoku before the timer is used
    /* 66 */ u16 savedCounter;  // copied into waitCounter by set43_gensoku when the sequence ends
    /* 68 */ u8 flag;           // non-zero: set43_wait clears linkedEntity
    /* 69 */ u8 unk_69[7];
    /* 70 */ u16 limit;         // compared with subtimer in set43_kasoku
    /* 72 */ u8 reverse;        // type bit 2
    /* 73 */ u8 unk_73;
    /* 74 */ u8 *cellAttr;      // attribute byte of the map cell under the actor (BG_BUFF_.attr)
    /* 78 */ s16 areaX;         // corner of the area the actor watches
    /* 7a */ s16 areaY;
    /* 7c */ u16 areaWidth;     // used when the actor faces up or down (type 0 or 2)
    /* 7e */ u16 areaHeight;    // used when it faces left or right (type 1 or 3)
} Vars_Set43;

extern const EntityFunc set43Table[]; // set43Table, indexed by action
extern const u16 data_020dab6c[];     // speed per direction, indexed by (type >> 4) & 3
#include "engine/frame_counter.h"
#include "engine/em12_type_masks.h"
int switchcheck(Entity *e);
void setwind(Entity *e);
void plmove(Entity *e);

#endif
