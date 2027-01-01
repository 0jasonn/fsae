#ifndef ACTOR_OBJECT_TAIMATSU_H
#define ACTOR_OBJECT_TAIMATSU_H

#include "engine/objwork.h"
#include "actor/object/setcommon.h"
#include "game/frame_load.h" // areaOrigins: (x, y) u16 pair per area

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
