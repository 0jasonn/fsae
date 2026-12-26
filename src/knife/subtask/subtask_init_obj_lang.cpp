#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "engine/screen_globals.h"
#include "knife/subtask/subtask_data.h"

// subTask_init_obj_lang (0x0209c62c): copies the language-specific data block into a new buffer, opens it as a
// resource chunk and sends its object part. The block at screenObjInfo holds the source pointer and the buffer.


s32 _get_subtask_data_lang(s32 index);
s32 _get_subtask_data_size_lang(s32 index);

extern "C" void subTask_init_obj_lang(int a, int b);
void subTask_init_obj_lang(int a, int b) {
    OBJInfo *info;
    NNSG2dCharacterData *obj;
    s32 size;
    void *mem;

    if (a <= -1) {
        return;
    }
    info = (OBJInfo *)(u8 *)&screenObjInfo;
    info->langCharBuf = (void *)((s32)subtaskLangData + _get_subtask_data_lang(a));
    size = _get_subtask_data_size_lang(a);
    mem = EL_GetGlobalAdr(size, 0x20);
    MI_CpuCopy8(info->langCharBuf, mem, size);
    info->langCharBuf = mem;
    NNS_G2dGetUnpackedCharacterData(mem, &info->langCharChunk);
    obj = info->langCharChunk;
    DC_FlushRange(obj->pRawData, obj->szByte);
    obj = info->langCharChunk;
    subTaskSendObjChar(obj->pRawData, b, obj->szByte);
}
