#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "ui/widget/pane.h"
#include "engine/rec_half_api.h"
#include "engine/arc_resource_accessor.h"

// rec_half: function ArcResourceAccessor_setVariant (0x020b72e0), matching.

// ArcResourceAccessor_setVariant(self, value) (0x020b72e0, provisional name): sets the two character code of the variant directory
void ArcResourceAccessor_setVariant(void *self, u32 value) {
    ((ArcResourceAccessor *)self)->variant = value;
}
