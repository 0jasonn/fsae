#include "types.h"
#include "sdk/os/os_terminate.h"

extern const s32 aidConvMapTwoPlayers[];

namespace Knife {
namespace Comm {

int GetAIDConvMap(int count, const int *aids) {
    if (count <= 0) return 0;
    if (count == 1) return 0;
    if (count == 2) return aidConvMapTwoPlayers[aids[1]];

    switch (aids[1]) {
    case 1:
        switch (aids[2]) {
        case 2: return 0;
        default: return 1;
        }
    case 2: return aids[2] == 1 ? 2 : 4;
    case 3: return aids[2] == 1 ? 3 : 5;
    default: OS_Terminate(); return 0;
    }
}

}
}

