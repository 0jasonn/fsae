#include "engine/functions.h"
#include "global.h"
#include "types.h"

// ctrl_leaf: functions ResPlayerPool_release (0x020bc1fc), Ctrl_lookupEntry (0x020bc51c), ManualTocPanel_getPageHeight (0x020bc574) and
// ResPlayerPool_getPlayer (0x020bc260), provisional names. Each function is in its own unit (the addresses are not contiguous).

// ResPlayerPool_release() (0x020bc1fc, provisional name): does nothing
extern "C" void ResPlayerPool_release(void);
void ResPlayerPool_release(void) {
}
