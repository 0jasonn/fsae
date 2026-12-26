#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "engine/packed_reset_api.h"
#include "engine/packed_set_api.h"

// packed_reset_2: function ArcResourceAccessor_deletingDtor (0x020b735c), matching. It follows ArcResourceAccessor_dtor. The base destructor
// is ResourceAccessor_baseDtor (0x020b70fc), then the block is freed through operator delete.

// ArcResourceAccessor_deletingDtor(self) (0x020b735c, provisional name): deleting destructor of ArcResourceAccessor, returns self
void *ArcResourceAccessor_deletingDtor(void *self) {
    ResourceAccessor_baseDtor(self);
    operator delete(self);
    return self;
}
