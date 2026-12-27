#include "engine/functions.h"
#include "global.h"
#include "types.h"

// Direction from e towards target (tail call to the shared direction helper)
u8 GetFacingDirection(Entity *e, Entity *target) {
    return CalculateDirectionToEntity(e, target);
}
