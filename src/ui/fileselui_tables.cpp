// Tables of the file select screens: the objects of the rows and buttons, the d-pad neighbours of the mode buttons and
// the values drawn on a file slot.

#include "ui/fileselui_tables.h"
#include "knife/subtask/subtask.h"

extern const RowObjects3 fileSelMoveRowIds = {{{5, 6}, {7, 8}, {9, 10}}};
extern const RowObjects3 fileSelUpdateRowIds = {{{5, 6}, {7, 8}, {9, 10}}};
extern const FileSelDrawTable fileSel_slotDrawTable = {{
    {21, 6, subtask_draw_total_ruppy},
    {22, 5, subtask_draw_medal},
    {8, 6, subtask_draw_daikaitengiri},
    {10, 6, subtask_draw_mastersword},
    {2, 5, subtask_draw_kazenosinden},
    {13, 6, subtask_draw_tokinoshinden},
    {15, 6, subtask_draw_shuurenjo},
    {26, 4, subtask_draw_mori_key},
    {27, 4, subtask_draw_ice_key},
    {28, 4, subtask_draw_fire_key},
}};

extern const RowObjects3 modeSelLeaveRowIds = {{{5, 6}, {7, 8}, {9, 10}}};
extern const RowObjects2 modeSelRemoveYesNoIds = {{{17, 18}, {15, 16}}};
extern const RowObjects3 modeSelRemoveRowIds = {{{5, 6}, {7, 8}, {9, 10}}};

extern const RowObjects2 playStyleSelRowIds = {{{19, 20}, {21, 22}}};
extern const RowObjects2 groupCreateRowIds = {{{26, 27}, {28, 29}}};

extern const RowObjects3 modeSelMainButtonIds = {{{11, 12}, {13, 14}, {15, 16}}};
extern const RowObjects3 fileSelResetRowIds = {{{5, 6}, {7, 8}, {9, 10}}};
extern const ModeSelNeighbors modeSel_neighborTable = {{-1, 1, -1, -1, 0, -1, -1, 2, 0, -1, 1, -1}};
extern const RowObjects3 modeSelCopyRowIds = {{{5, 6}, {7, 8}, {9, 10}}};
extern const RowObjects3 modeSelMoveButtonIds = {{{11, 12}, {13, 14}, {15, 16}}};
extern const RowObjects3 modeSelMainRowIds = {{{5, 6}, {7, 8}, {9, 10}}};
extern const RowObjects3 modeSelLeaveButtonIds = {{{11, 12}, {13, 14}, {15, 16}}};
