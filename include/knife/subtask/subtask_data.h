#ifndef KNIFE_SUBTASK_SUBTASK_DATA_H
#define KNIFE_SUBTASK_SUBTASK_DATA_H

#include "engine/entity.h"

struct NNSG2dOamManagerInstance;
s32 _get_subtask_data(s32 index);
s32 _get_subtask_data_size(s32 index);
void InitOamManager(NNSG2dOamManagerInstance *manager);

extern u32 data_0217a2b8[]; // slot table of the subtask buffers: 0x20 bytes per entry, released by subTask_free_slot

#endif
