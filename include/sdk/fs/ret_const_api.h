#ifndef SDK_FS_RET_CONST_API_H
#define SDK_FS_RET_CONST_API_H

// Functions defined in src/engine/ret_const*.cpp.

#include "engine/entity.h"

#ifdef __cplusplus
extern "C" {
#endif
u32 FSi_EmptyArchiveProc(u32 unused, u32 arg);
u32 FSi_EmptyReadCallback(void);
u32 FSi_EmptyWriteCallback(void);
#ifdef __cplusplus
}
#endif

#endif
