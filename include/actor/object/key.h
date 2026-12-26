#ifndef ACTOR_OBJECT_KEY_H
#define ACTOR_OBJECT_KEY_H

#include "engine/entity.h"

// Actor fields of the key family, file-local.
typedef struct Vars_Key {
    /* 00 */ u8 unk_00[0x60];
    /* 60 */ u8 posIndex; // index into trigTable for the position on the key's circle
} Vars_Key;

extern s16 key_initTable[]; // shared by the key, silver door and lever init, [type][3] flat

#endif
