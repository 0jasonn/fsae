#ifndef KNIFE_COMM_WIRELESSMANAGER_CONNECTED_API_H
#define KNIFE_COMM_WIRELESSMANAGER_CONNECTED_API_H

// Functions defined in src/engine/wirelessmanager_connected*.cpp.

#include "engine/entity.h"

extern "C" {
u16 Knife_Comm_WirelessManager_getConnectedAIDs(const void *self); // wirelessmgr_aid.cpp
s32 Knife_Comm_WirelessManager_sdkGetLinkLevel(void *self);
}

#endif
