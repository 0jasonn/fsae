#include "engine/functions.h"
#include "global.h"
#include "game/pending_ptr_api.h"

// Functions in this file (names invented, the debug build has none; the role of wirelessIconCharNo is not known yet):
//   Knife_Message_setPendingPtr (setter), Knife_Message_getPendingPtr (getter)

extern void *wirelessIconCharNo; // one pointer, set by the setter and read by the getter

// Stores the pointer in wirelessIconCharNo (0x020a3778, name invented)
extern "C" void Knife_Message_setPendingPtr(void *p);
void Knife_Message_setPendingPtr(void *p) {
    wirelessIconCharNo = p;
}

// Returns wirelessIconCharNo (0x020a3788, name invented)
void *Knife_Message_getPendingPtr(void) {
    return wirelessIconCharNo;
}
