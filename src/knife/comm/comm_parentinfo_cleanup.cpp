#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "knife/comm/comm_parentinfo.h"

// Knife::Comm::ParentInfo::cleanup (0x0209096c) and decrementTTL (0x0209099c): cleanup marks the slot empty and clears
// the bss description block; decrementTTL counts the time to live down and cleans up when it runs out.


namespace Knife {
namespace Comm {

// ParentInfo::cleanup() (0x0209096c)
void ParentInfo::cleanup(void) {
    emptyFlag = 1;
    MI_CpuFill8(&bssDesc, 0, sizeof(bssDesc));
    linkLevel = 0;
    ttl = 0;
}

// ParentInfo::decrementTTL() (0x0209099c): nothing for an empty slot
void ParentInfo::decrementTTL(void) {
    if (emptyFlag != 0) {
        return;
    }
    ttl = ttl - 1;
    if (ttl > 0) {
        return;
    }
    cleanup();
}

}
}
