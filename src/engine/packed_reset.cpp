#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "ui/widget/pane.h"
#include "engine/packed_reset_api.h"
#include "engine/packed_set_api.h"

// packed_reset: function ArcResourceAccessor_dtor (0x020b7348), matching. It calls ResourceAccessor_baseDtor (0x020b70fc).

// ArcResourceAccessor_dtor(self) (0x020b7348, provisional name): calls ResourceAccessor_baseDtor and returns self
void *ArcResourceAccessor_dtor(void *self) {
    ResourceAccessor_baseDtor(self);
    return self;
}
