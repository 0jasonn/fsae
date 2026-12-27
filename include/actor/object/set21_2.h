#ifndef ACTOR_OBJECT_SET21_2_H
#define ACTOR_OBJECT_SET21_2_H

#include "engine/functions.h"
#include "actor/object/set1f.h" // Cockpit_GetTableByte

// Functions and tables the set21 init uses.
extern "C" void RegisterInteractEntity(Entity *e); // for the A button check of the players
extern const u8 set21_hitbox[];              // hitbox table of the set21 actor (set21_hitbox)
// Actor fields of the Set21 item-carrier (file-local overlay).
typedef struct Vars_Set21 {
    /* 00 */ u8 unk_00[0x7c];
    /* 7c */ u8 player; // player index (0-3) the item belongs to
} Vars_Set21;

void itemget_message(Entity *e);           // 0x02065e14, original itemget_message(OBJ_WORK_*) (C++ linkage)
void set21_init(Entity *e);                // 0x02065a94
void set21_move(Entity *e);                // 0x02065c40, original set21_move(OBJ_WORK_*) (C++ linkage)

#endif
