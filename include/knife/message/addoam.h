#ifndef KNIFE_MESSAGE_ADDOAM_H
#define KNIFE_MESSAGE_ADDOAM_H

#include "engine/functions.h"
#include "knife/subtask/subtask.h"
#include "ui/widget/uiobject.h"
#include "ui/oam_entry.h"

// Size in pixels of an OAM object
typedef struct UiOamSize {
    u32 w;
    u32 h;
} UiOamSize;

// One OAM entry read as words
typedef struct UiOamWord {
    u32 y : 8;
    u32 attr0Mid : 6;
    u32 shape : 2;
    u32 x : 9;
    u32 attr1Mid : 5;
    u32 size : 2;
    u32 attr2;
} UiOamWord;

#include "engine/screen_globals.h"

#endif
