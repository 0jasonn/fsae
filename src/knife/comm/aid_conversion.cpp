#include "types.h"

extern const s32 data_020deab8[];
extern "C" void OS_Terminate(void);

namespace Knife {
namespace Comm {

int GetAIDConvMap(int count, const int *aids) {
    if (count <= 0) return 0;
    if (count == 1) return 0;
    if (count == 2) return data_020deab8[aids[1]];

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

