#include "engine/functions.h"
#include "game/scene.h"
#include "global.h"

// Reset of the pause state and the two switches that block and allow pause requests.

// Clears the pause state and the pause dialog window
void Scene_ResetOverlayState(void) {
    MemClearFast(&pauseState, sizeof(pauseState));
    Knife_Message_selectionDialog_clear(&pauseDialogWindow);
    frameCounter.pauseRequest = 0;
}

// Block and unblock the pause request
void Scene_SetFlag5(void) {
    pauseState.pauseBlocked = 1;
}

// Allows pause requests again.
void Scene_ClearFlag5(void) {
    pauseState.pauseBlocked = 0;
}
