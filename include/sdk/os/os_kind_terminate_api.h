#ifndef SDK_OS_OS_KIND_TERMINATE_API_H
#define SDK_OS_OS_KIND_TERMINATE_API_H

// Functions defined in src/engine/os_kind_terminate*.cpp.

#include "engine/entity.h"

#ifdef __cplusplus
extern "C" {
#endif
void Os_TerminateByKind(u32 unused, u32 code);
#ifdef __cplusplus
}
#endif

#endif
