#ifndef KNIFE_MESSAGE_ADDOAM_H
#define KNIFE_MESSAGE_ADDOAM_H

#include "engine/functions.h"
#include "knife/subtask/subtask.h"
#include "ui/widget/uiobject.h"
#include "ui/oam_entry.h"

// Size in pixels of an OAM object for each shape and size (12 entries, the rodata table data_020de998)
typedef struct UiOamSize {
    u32 w;
    u32 h;
} UiOamSize;

typedef struct UiOamSizeTable {
    UiOamSize entry[12];
} UiOamSizeTable;

// attr0 and attr1 of an OAM entry read as one word
typedef struct UiOamWord {
    u32 y : 8;
    u32 attr0Mid : 6;
    u32 shape : 2;
    u32 x : 9;
    u32 attr1Mid : 5;
    u32 size : 2;
} UiOamWord;

extern const UiOamSizeTable data_020de998;
extern const UiOamSizeTable data_020dea58; // the copy of the table that addOamUiObj reads
#include "engine/screen_globals.h"

#endif
