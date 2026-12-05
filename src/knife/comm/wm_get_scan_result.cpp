#include "knife/comm/interrupt_section.h"

namespace Knife {
namespace Comm {

const ParentInfo *WirelessManager::getScanResult(int index) const {
    InterruptDisabledSection section;
    const ParentInfo *parent = &parents[index];
    if (parent->emptyFlag != 0) {
        return 0;
    }
    return parent;
}

}
}
