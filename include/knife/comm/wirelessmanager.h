#ifndef KNIFE_COMM_WIRELESSMANAGER_H
#define KNIFE_COMM_WIRELESSMANAGER_H

#include "types.h"
#include "sdk/wm/wm_datasharing.h"
#include "sdk/runtime/cxx_exception.h"
#include "knife/comm/wm_work.h"
#include "knife/comm/wm_irq.h"
#include "sdk/os/os_boot.h"
#include "engine/functions.h"
#include "knife/comm/wireless_names.h"

// Knife::Comm::WirelessManager prototypes of the wip units; functions.h is not included by the units that define functions
// whose return types differ there (turnOn, turnOff, reset return BOOL).

// Knife::Comm::WirelessManager vtable pointer (rodata), stored at +0 of the manager by the constructor.
extern char Knife_Comm_WirelessManager_vtable[];

#ifdef __cplusplus
extern "C" {
#endif
void *Knife_Comm_WirelessManager_dtor_WirelessManager_0923fc(void *self);
void Knife_Comm_WirelessManager_stepNextChannel(void *self);
BOOL Knife_Comm_WirelessManager_setEntry(void *self, BOOL flag);
BOOL Knife_Comm_WirelessManager_reset(void *self);
void Knife_Comm_WirelessManager_update(void *self);
s32 Knife_Comm_WirelessManager_getMaxParents(void *self);
u32 WM_SetEntry(void *callback, BOOL flag);
s32 WM_StartMP(void *callback, void *recvBuf, u16 recvSize, void *sendBuf, u16 sendSize, s32 flag);
void Knife_Comm_WirelessManager_callback_WM_StartMP(void *result);
s32 WM_EndMP(void *callback);
s32 WM_SetGameInfo(void *callback, void *gameInfo, u16 unk2, u32 unk3, u16 unk4, u8 unk5);
s32 Knife_Comm_WirelessManager_getLinkLevel(void *self);
BOOL Knife_Comm_WirelessManager_updateUserGameInfo(void *self);
void Knife_Comm_WirelessManager_update_parent(void *self);
void Knife_Comm_WirelessManager_update_child(void *self);
void *WM_GetSharedDataAddress(void *buf, void *table, u16 index);
void Knife_Comm_WirelessManager_callback_WM_EnableStep(void *result);
void Knife_Comm_WirelessManager_callback_WM_PowerOffStep(void *result);
void Knife_Comm_WirelessManager_callback_WM_Reset(void *result);
void Knife_Comm_WirelessManager_update_idle2child(void *self);
#ifdef __cplusplus
}
#endif

#endif
