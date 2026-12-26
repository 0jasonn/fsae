#include "engine/functions.h"
#include "ui/stagesel_common.h"
#include "sdk/os/os_protection.h"
#include "knife/app/knife_app.h"
#include "engine/radar_init.h"
#include "engine/screen_globals.h"
#include "knife/subtask/subtask_data.h"
#include "knife/subtask/subtask_work.h"
#include "sdk/mi/mi_uncompress.h"
#include "engine/sound/m4a.h"
#include "global.h"
#include "types.h"
#include "knife/subtask/subtask_init.h"

// subTaskInit_lang (0x0209bbb4): frees the block of the previous language, loads the compressed subtask file of the
// language (ten entries, "./subtask_<region>_<lang>.cmp"), decompresses it into a new global buffer and keeps the
// buffer in data_0212c560.

extern void *data_0212c560;

void subTaskInit_lang(int language) {
    u32 size;
    void *file;
    void *block;

    if (data_0212c560 != 0) {
        GlobalFree(data_0212c560);
        data_0212c560 = 0;
    }
    switch (language) {
    case 0:
        file = loadFile(&size, "./subtask_jp.cmp", -32);
        break;
    case 1:
        file = loadFile(&size, "./subtask_us_en.cmp", -32);
        break;
    case 2:
        file = loadFile(&size, "./subtask_eu_en.cmp", -32);
        break;
    case 3:
        file = loadFile(&size, "./subtask_eu_gr.cmp", -32);
        break;
    case 4:
        file = loadFile(&size, "./subtask_eu_fr.cmp", -32);
        break;
    case 5:
        file = loadFile(&size, "./subtask_us_fr.cmp", -32);
        break;
    case 6:
        file = loadFile(&size, "./subtask_eu_sp.cmp", -32);
        break;
    case 7:
        file = loadFile(&size, "./subtask_us_sp.cmp", -32);
        break;
    case 8:
        file = loadFile(&size, "./subtask_eu_it.cmp", -32);
        break;
    case 9:
        file = loadFile(&size, "./subtask_eu_du.cmp", -32);
        break;
    }
    block = EL_GetGlobalAdr(*(u32 *)file >> 8, 4);
    MI_UncompressLZ16(file, block);
    GlobalFree(file);
    data_0212c560 = block;
}

// subTaskInit (0x0209bcf4): clears the subtask buffers and the two backdrop colours, sets up the status work block in
// DTCM (subTaskWork) with its four player entries, loads the common subtask file and then the language data and the
// OAM manager
void subTaskInit(void) {
    SubtaskStatusWork **workPtr; // subTaskWork as the pointer to the status work
    s32 i;
    u32 size;
    void *file;
    void *block;

    *(u16 *)0x05000000 = 0x7fff;
    *(u16 *)0x05000400 = 0x7fff;
    MI_CpuFill8(&screenResources, 0, 0x3110);
    OS_EnableDTCM();
    MI_CpuFill8(data_02fe00a8, 0, 0x948);
    workPtr = (SubtaskStatusWork **)&subTaskWork;
    *workPtr = (SubtaskStatusWork *)data_02fe00a8;
    for (i = 0; i < 4; i++) {
        SUBTASK_PLAYER_WORK *status = &(*workPtr)->status[i];
        status->linkOk = 0;
        screenResources.linkShown[i] = status->linkOk;
        status->playerColor = i;
        status->daikaitengiri = 0;
        status->mastersword = 0;
        status->kazenosinden = 0;
        status->tokinoshinden = 0;
        status->shuurenjo = 0;
        status->moriKey = 0;
        status->iceKey = 0;
        status->fireKey = 0;
        status->medalValue = 0;
        status->ruppyValue = 0;
    }
    (*workPtr)->status[0].isLocal = 1;
    data_0212c55c = 0;
    file = loadFile(&size, "./subtask.cmp", 0x20);
    block = EL_GetGlobalAdr(*(u32 *)file >> 8, 4);
    MI_UncompressLZ16(file, block);
    GlobalFree(file);
    data_0212c55c = (u8 *)block;
    data_0212c560 = 0;
    subTaskInit_lang(KnifeApp_getCurrentLanguage(KnifeApp_getInstance()));
    InitOamManager((NNSG2dOamManagerInstance *)&screenResources);
    subTaskId = 0x7f;
    ChangeSubTask(0);
}
