#ifndef ACTOR_OBJECT_SET3D_H
#define ACTOR_OBJECT_SET3D_H

// Prototypes used by src/actor/object/set3d.cpp that engine/functions.h does not declare yet (to be moved there).
#include "engine/functions.h"

void set3dyure(Entity *e);     // 0x0205d940, original name set3dyure(OBJ_WORK_*)
Entity *settail(Entity *e); // 0x0205d8e4, original name settail(OBJ_WORK_*), returns the child it creates

typedef struct Vars_Set3d {
    /* 00 */ u8 unk_00[0x1c];
    /* 1c */ u32 settingsWord; // sprite settings word, bit 2 is set by set3dyure
    /* 20 */ u8 unk_20[0x64 - 0x20];
    /* 64 */ u16 timer64;
    /* 66 */ u8 unk_66[2];
    /* 68 */ u32 waitCount;
    /* 6c */ u32 stalkTimer;  // 0x5a when the stalking body reaches its player (set3d_stalk)
    /* 70 */ u8 unk_70[4];
    /* 74 */ u8 rupeeDropCount;
    /* 75 */ u8 shortDropCount;
} Vars_Set3d;

extern const u8 set3d_hitbox[]; // hitbox of the hunting body

void set3d_init(Entity *e); // 0x0205cfac

void set3d_setWaitOne(Entity *e); // 0x0205d9c8, src/actor/object/set3d_4.cpp

#endif
