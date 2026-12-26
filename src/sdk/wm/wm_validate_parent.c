#include "sdk/wm/wm_validate_parent.h"

typedef struct WMParentParameter {
    u8 unk_00[4];
    u16 userGameInfoLength;
    u8 unk_06[0x12];
    u16 beaconPeriod;
    u8 unk_1a[0x18];
    u16 channel;
} WMParentParameter;

// Provisional name. Check the parent parameter limits used by the SDK.
BOOL WMi_ValidateParentParameter(const void *parameter) {
    const WMParentParameter *param = (const WMParentParameter *)parameter;
    if (param->userGameInfoLength > 0x70) {
        return FALSE;
    }
    if (param->beaconPeriod < 0xa || param->beaconPeriod > 0x3e8) {
        return FALSE;
    }
    if (param->channel < 1 || param->channel > 0xe) {
        return FALSE;
    }
    return TRUE;
}
