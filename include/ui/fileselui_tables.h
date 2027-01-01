#ifndef UI_FILESELUI_TABLES_H
#define UI_FILESELUI_TABLES_H

// Tables of the file select screens (ui/fileselui_tables.cpp). The functions of ui/fileselui_view.cpp copy them to
// local variables; in the original they were the initial values of these.

#include "types.h"

// Objects of the rows of a screen (indices into fileSelCtrl.uiObjects): the highlighted and the normal one of each row
typedef struct RowObjects3 {
    u8 id[3][2];
} RowObjects3;

typedef struct RowObjects2 {
    u8 id[2][2];
} RowObjects2;

// For each of the three mode buttons the one reached by the d-pad: up, down, left, right, -1 for none
typedef struct ModeSelNeighbors {
    s8 next[12];
} ModeSelNeighbors;

// The values drawn on a file slot: the cell position within the slot and the draw function
typedef struct FileSelDrawEntry {
    u8 x;
    u8 y;
    void (*draw)(s32 x, s32 y, u32 value, u8 *buf);
} FileSelDrawEntry;

typedef struct FileSelDrawTable {
    FileSelDrawEntry entry[10];
} FileSelDrawTable;

extern const RowObjects3 fileSelMoveRowIds;   // the three files, used by fileSelUIView_move
extern const RowObjects3 fileSelUpdateRowIds; // ... the update
extern const RowObjects3 fileSelResetRowIds;  // ... fileSelUIView_resetFileTagPos
extern const RowObjects3 modeSelLeaveRowIds;  // ... and the states of the mode select screen
extern const RowObjects3 modeSelMainRowIds;
extern const RowObjects3 modeSelCopyRowIds;
extern const RowObjects3 modeSelRemoveRowIds;
extern const RowObjects3 modeSelMainButtonIds; // the three mode buttons
extern const RowObjects3 modeSelMoveButtonIds;
extern const RowObjects3 modeSelLeaveButtonIds;
extern const RowObjects2 modeSelRemoveYesNoIds;
extern const RowObjects2 playStyleSelRowIds;
extern const RowObjects2 groupCreateRowIds;
extern const ModeSelNeighbors modeSel_neighborTable;
extern const FileSelDrawTable fileSel_slotDrawTable;

#endif
