#ifndef ACTOR_OBJECT_SET21_2_H
#define ACTOR_OBJECT_SET21_2_H

#include "engine/functions.h"
#include "actor/object/set1f.h" // Cockpit_GetTableByte

// Callees and tables of the set21 init that engine/functions.h does not declare yet.
extern "C" void func_02085fac(Entity *e);     // thumb, no original name
extern const u8 data_02115ad8[];              // hitbox table of the set21 actor (data_02115ad8)
// Actor fields of the Set21 item-carrier (file-local overlay).
typedef struct Vars_Set21 {
    /* 00 */ u8 unk_00[0x7c];
    /* 7c */ u8 player; // player index (0-3) the item belongs to
} Vars_Set21;

void itemget_message(Entity *e);           // 0x02065e14, original itemget_message(OBJ_WORK_*) (C++ linkage)
void set21_init(Entity *e);                // 0x02065a94
void set21_move(Entity *e);                // 0x02065c40, original set21_move(OBJ_WORK_*) (C++ linkage)

#endif
