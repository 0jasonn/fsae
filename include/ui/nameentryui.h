#ifndef UI_NAMEENTRYUI_H
#define UI_NAMEENTRYUI_H

#include "types.h"

typedef struct NameEntryLoadTable {
    u16 entry[3];
} NameEntryLoadTable;

extern const NameEntryLoadTable data_020deb88;
extern u8 data_02180cbc[];

extern "C" {
void nameEntryUIView_updateScreen(void *self, s32 mode);
void nameEntryUIView_loadScreen(void *self);
void nameEntryUIView_moveOut(void *self);
void nameEntryUIView_pushAKey(void *self);
}

// These keep their C++ linkage.
u16 nameEntryUIView_getSelectedText(void *self);
u16 nameEntryUIView_jpMojiCheck(void *self, u16 ch);
void nameEntryUIView_backspace(void *self);

#endif
