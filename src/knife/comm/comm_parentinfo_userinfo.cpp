#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "knife/comm/comm_parentinfo.h"

// Knife::Comm::ParentInfo::getUserGameInfo (0x0209083c)

namespace Knife {
namespace Comm {

// ParentInfo::getUserGameInfo() const (0x0209083c): the user game info block (after the header when the magic is present)
const void *ParentInfo::getUserGameInfo(void) const {
    if (bssDesc.gameInfo.userGameInfoLength >= 8) {
        if (getKnifeGameInfo()->magic == 0x464e4b) {
            return getKnifeGameInfo() + 1;
        }
    }
    return bssDesc.gameInfo.userGameInfo;
}

}
}
