#include "engine/functions.h"
#include "knife/subtask/subtask_data.h"
#include "global.h"
#include "knife/subtask/subtask.h"
#include "engine/screen_globals.h"

// Subtask buffer release, 0x0209d690 to 0x0209d78c: frees the slot and object info blocks.

// subTask_free_slot (0x0209d690): frees the two pointer slots of entry index (each slot is a pointer and a size word)
void subTask_free_slot(s32 index) {
    u32 *slot = (u32 *)&screenResources.bg[index];

    if (slot[0] != 0) {
        GlobalFree((void *)slot[0]);
        slot[0] = 0;
        slot[1] = 0;
    }
    if (slot[2] != 0) {
        GlobalFree((void *)slot[2]);
        slot[2] = 0;
        slot[3] = 0;
    }
    if (slot[4] != 0) {
        GlobalFree((void *)slot[4]);
        slot[4] = 0;
        slot[5] = 0;
    }
    if (slot[6] != 0) {
        GlobalFree((void *)slot[6]);
        slot[6] = 0;
        slot[7] = 0;
    }
}

// subTask_free_objinfo (0x0209d714)
void subTask_free_objinfo(OBJInfo *info) {
    if (info->palBuf != 0) {
        GlobalFree(info->palBuf);
        info->palBuf = 0;
    }
    if (info->charBuf != 0) {
        GlobalFree(info->charBuf);
        info->charBuf = 0;
    }
    if (info->langCharBuf != 0) {
        GlobalFree(info->langCharBuf);
        info->langCharBuf = 0;
    }
    if (info->cellBuf != 0) {
        GlobalFree(info->cellBuf);
        info->cellBuf = 0;
        info->cellBank = 0;
    }
    if (info->animBuf != 0) {
        GlobalFree(info->animBuf);
        info->animBuf = 0;
    }
}
