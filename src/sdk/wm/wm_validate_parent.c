#include "sdk/wm/wm_validate_parent.h"
#include "sdk/wm/wm_standard.h"

// Provisional name. Check the parent parameter limits used by the SDK.
BOOL WMi_ValidateParentParameter(const void *parameter) {
    const WmParentParam *param = (const WmParentParam *)parameter;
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
