#ifndef SDK_WM_WM_SLEEP_H
#define SDK_WM_WM_SLEEP_H

#include "engine/entity.h"

#ifdef __cplusplus
extern "C" {
#endif
void WMi_RegisterSleepCallback(void);
void WMi_UnregisterSleepCallback(void);
void OSi_TerminateThunk(void);
#ifdef __cplusplus
}
#endif

#endif
