#ifndef KNIFE_COMM_WIRELESS_MANAGER_METHODS_H
#define KNIFE_COMM_WIRELESS_MANAGER_METHODS_H

// Declarations for the Knife::Comm::WirelessManager methods turnOn, turnOff, reset, endParent, disconnect,
// updateUserGameInfo and internalReset (all return BOOL, as the original does), and the inline WmInterruptSection.

#include "types.h"
#include "knife/comm/wireless_manager.h"
#include "knife/comm/wirelessmanager.h"
#include "engine/functions.h"
#include "knife/comm/wireless_names.h"
#include "knife/comm/wm_irq.h"

// SDK and ROM functions the WirelessManager methods call.
extern "C" {
s32 WM_EndMP(void *callback);
s32 WM_SetGameInfo(void *callback, void *gameInfo, u16 unk2, u32 unk3, u16 unk4, u8 unk5);
void Knife_Comm_WirelessManager_callback_WM_EnableStep(void *result);
void Knife_Comm_WirelessManager_callback_WM_PowerOffStep(void *result);
void Knife_Comm_WirelessManager_callback_WM_Reset(void *result);
}

// C++-linkage ROM function (mangled symbol _Z40Knife_Comm_WirelessManager_isCallPendingPv).

// The functions implemented by agent C (all return BOOL, as the original does).
extern "C" {
BOOL Knife_Comm_WirelessManager_turnOn(void *self, BOOL on);
BOOL Knife_Comm_WirelessManager_turnOff(void *self);
BOOL Knife_Comm_WirelessManager_endParent(void *self);
BOOL Knife_Comm_WirelessManager_disconnect(void *self);
BOOL Knife_Comm_WirelessManager_updateUserGameInfo(void *self);
BOOL Knife_Comm_WirelessManager_internalReset(void *self);
}

#endif
