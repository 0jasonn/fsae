#ifndef ACTOR_OBJECT_TAIMATSU_H
#define ACTOR_OBJECT_TAIMATSU_H

#include "engine/objwork.h"
#include "actor/object/setcommon.h"
#include "game/frame_load.h" // data_0213492c: (x, y) u16 pair per area

// Taimatsu (torch puzzle) actor tables, renamed in scratch/agentF/renames.txt.
extern const EntityFunc taimatsu00_actions[]; // taimatsu00_actions, indexed by e->action
extern const EntityFunc taimatsu01_actions[]; // taimatsu01_actions, indexed by e->action
extern const u16 taimatsu_pairTable[];        // taimatsu_pairTable, (x, y) u16 pairs: offset of each of the 12 torches

// Taimatsu actor overlay: u16 words starting at 0x60 hold the packed torch positions.
typedef struct Vars_Taimatsu {
    /* 00 */ u8 unk_00[0x60];
    /* 60 */ u16 packed[12];
} Vars_Taimatsu;
#define VTP00(e) VARS(Vars_Taimatsu, e)

void tp00_init(Entity *e);   // 0x02059694
void tp00_wait(Entity *e);   // 0x02059730
void taimatsu_clear(Entity *e);
void make_question(Entity *e);
u8 taimatsu_count(Entity *e);

#endif
