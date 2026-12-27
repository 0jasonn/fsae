#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "engine/screen_globals.h"
#include "knife/subtask/subtask_data.h"

s32 _get_subtask_data_lang(s32 index);
s32 _get_subtask_data_size_lang(s32 index);

extern "C" void subTask_init_bg2_lang(int a, int b);
// Loads the language-specific character data a (-1 for none) of BG2 and sends it to VRAM at offset b.
void subTask_init_bg2_lang(int a, int b) {
    ScreenBgSlot *bg;
    NNSG2dCharacterData *obj;
    s32 size;
    void *mem;

    if (a <= -1) {
        return;
    }
    bg = &screenResources.bg[2];
    bg->langCharBuf = (void *)((s32)subtaskLangData + _get_subtask_data_lang(a));
    size = _get_subtask_data_size_lang(a);
    mem = EL_GetGlobalAdr(size, 0x20);
    MI_CpuCopy8(bg->langCharBuf, mem, size);
    bg->langCharBuf = mem;
    NNS_G2dGetUnpackedBGCharacterData(mem, &bg->langCharChunk);
    obj = bg->langCharChunk;
    DC_FlushRange(obj->pRawData, obj->szByte);
    obj = bg->langCharChunk;
    subTaskSendBgChar(2, obj->pRawData, b, obj->szByte);
}
