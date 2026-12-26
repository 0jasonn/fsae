#ifndef KNIFE_COMM_WM_IDLE2PARENT_H
#define KNIFE_COMM_WM_IDLE2PARENT_H

#include "types.h"
#include "sdk/wm/wm_standard.h"

// Names passed to handleResult by update_idle2parent (rodata strings)
extern char wmMeasureChannelName[]; // "WM_MeasureChannel"
extern char wmSetParentParameterName[]; // "WM_SetParentParameter"
extern char wmStartParentName[]; // "WM_StartParent"
extern char wmParentStartMpName[]; // "WM_StartMP"

#ifdef __cplusplus
extern "C" {
#endif
s32 WM_MeasureChannel(void *callback, u16 unk1, u16 unk2, u16 channel, u16 unk4);
void Knife_Comm_WirelessManager_update_idle2parent(void *self);
#ifdef __cplusplus
}
#endif

#endif
