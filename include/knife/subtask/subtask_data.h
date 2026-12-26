#ifndef KNIFE_SUBTASK_SUBTASK_DATA_H
#define KNIFE_SUBTASK_SUBTASK_DATA_H

#include "engine/entity.h"

struct NNSG2dOamManagerInstance;

// The two loaded subtask files: a table of offsets (one per entry, relative to the file) followed by the entries
extern s32 *subtaskDataTable; // the file shared by all languages
extern s32 *subtaskLangData;  // the file of the current language

s32 _get_subtask_data(s32 index);
s32 _get_subtask_data_size(s32 index);
void InitOamManager(NNSG2dOamManagerInstance *manager);


#endif
