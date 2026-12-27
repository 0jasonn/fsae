#include "engine/functions.h"
#include "global.h"

// Sound of Vaati floating (module gufu; gufu = Vaati).

typedef struct Vars_Gufu {
    /* 00 */ u8 unk_00[0x7f];
    /* 7f */ u8 sfxTimer; // counts down; when it is 0 the sound is played and the timer is reset to 0x3c
} Vars_Gufu;

// Plays sound 0xaf every 0x3c frames, counted in sfxTimer. To be called every frame. (fuyu = floating.)
void GufuFuyusnd(Entity *e) {
    if (VARS(Vars_Gufu, e)->sfxTimer != 0) {
        VARS(Vars_Gufu, e)->sfxTimer--;
        return;
    }
    VARS(Vars_Gufu, e)->sfxTimer = 0x3c;
    EnqueueSFX(0xaf);
}
