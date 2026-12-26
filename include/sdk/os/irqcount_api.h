#ifndef SDK_OS_IRQCOUNT_API_H
#define SDK_OS_IRQCOUNT_API_H

// Functions defined in src/engine/irqcount*.cpp.

#include "engine/entity.h"

#ifdef __cplusplus
extern "C" {
#endif
u32 OS_DisableScheduler(void);
u32 OS_EnableScheduler(void);
void OS_SetThreadDestructor(void *obj, u32 value);
void Os_EnableIrqAndHalt(void);
#ifdef __cplusplus
}
#endif

#endif
