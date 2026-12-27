#ifndef ENGINE_RES_CURSOR_API_H
#define ENGINE_RES_CURSOR_API_H

// Functions defined in src/engine/res_cursor*.cpp.

#include "engine/entity.h"
#include "engine/res_anim.h"

extern "C" {
void ResCursor_Clear(ResAnimCallback *callback);
s32 ResCursor_Seek(ResAnimCursor *cursor, u32 index);
s32 ResCursor_SeekAndReset(ResAnimCursor *cursor, u32 index);
s32 ResCursor_InitRange(ResAnimCursor *cursor);
s32 ResCursor_SetTableAndInit(ResAnimCursor *cursor, ResAnimSequence *sequence);
s32 ResCursor_Tick(ResAnimCursor *cursor, s32 frames);
void ResCursor_Init(ResAnimCursor *cursor);
u32 ResCursor_GetContent(ResAnimCursor *cursor);
void VramObj_Copy16(const void *src, u32 dst, u32 size);
void VramObj_Copy16Offset(const void *src, u32 dst, u32 size);
}

#endif
