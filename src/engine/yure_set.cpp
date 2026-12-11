#include "engine/functions.h"
#include "game/rankingsave.h"
#include "global.h"

// YureSet (0x0205747c, original name): sets the screen shake value and mode (the low two bits of the mode).
void YureSet(int a, int b) {
    mapState.yureValue = a;
    mapState.yureMode = b & 3;
}
