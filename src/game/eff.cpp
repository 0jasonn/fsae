#include "engine/functions.h"
#include "global.h"
#include "game/eff.h"
#include "engine/screen_globals.h"
#include "knife/subtask/subtask_init.h"

// Screen effects (module eff): the table of running effects (effWorks) and the cut, fade and white effects.

// Returns the number of running screen effects.
s32 eff_get_state(void) {
    return screenResources.effCount;
}

// effwk_add() (0x0209b79c): appends a zeroed entry to the table and returns it.
EffWork *effwk_add(void) {
    EffWork *work = (EffWork *)effWorks + effCount;

    MI_CpuFill8(work, 0, 16);
    effCount++;
    return work;
}

// Removes the entry at index. (It is meant to move the later entries down, but copies from this entry to the next one,
// as the original does.)
void effwk_del(void *work, s32 index) {
    MI_CpuCopy8(work, (u8 *)work + 0x10, (effCount - (index + 1)) << 4);
    effCount--;
}

// eff_cut_out(void*, long) (0x0209b810): cut out effect, removes the entry.
int eff_cut_out(void *work, s32 index) {
    screenFlags.brightness = -16;
    effwk_del(work, index);
    return 1;
}

// eff_cut_in_init() (0x0209b830): adds a cut in entry.
void eff_cut_in_init(void) {
    EffWork *work;

    screenResources.effCount = 0;
    work = effwk_add();
    work->kind = 2;
    screenFlags.brightness = 0;
}

// eff_cut_in(void*, long) (0x0209b860): cut in effect, removes the entry.
int eff_cut_in(void *work, s32 index) {
    screenFlags.brightness = 0;
    effwk_del(work, index);
    return 1;
}

// eff_fade_out_init(long) (0x0209b880): adds a fade out entry that darkens by speed each frame.
void eff_fade_out_init(s32 speed) {
    EffWork *work;

    screenResources.effCount = 0;
    work = effwk_add();
    work->kind = 3;
    work->level = 0;
    work->speed = -speed;
    screenFlags.brightness = work->level >> 12;
}

// Advances the fade out; removes the entry once the level reaches -1.0.
int eff_fade_out(void *work, s32 index) {
    EffWork *w = (EffWork *)work;
    s32 *brightness = &screenFlags.brightness; // local pointer: keeps the global's address in its own register
    s32 ret = 0;
    s32 level = w->level;

    *brightness = level >> 12;
    level += w->speed;
    w->level = level;
    if (level <= -0x10000) {
        *brightness = -16;
        effwk_del(work, index);
        ret = 1;
    }
    return ret;
}

// eff_fade_in_init(long) (0x0209b90c): adds a fade in entry starting at -0x10000.
void eff_fade_in_init(s32 speed) {
    EffWork *work;

    screenResources.effCount = 0;
    work = effwk_add();
    work->kind = 4;
    work->level = -0x10000;
    work->speed = speed;
    screenFlags.brightness = work->level >> 12;
}

// Advances the fade in; removes the entry once the level reaches 0.
int eff_fade_in(void *work, s32 index) {
    EffWork *w = (EffWork *)work;
    s32 *brightness = &screenFlags.brightness; // local pointer: keeps the global's address in its own register
    s32 ret = 0;
    s32 level = w->level;

    *brightness = level >> 12;
    w->level = level + w->speed;
    if (w->level >= 0) {
        *brightness = 0;
        effwk_del(work, index);
        ret = 1;
    }
    return ret;
}

// Like eff_fade_in, for entries of kind 5.
int eff_fade_in2(void *work, s32 index) {
    EffWork *w = (EffWork *)work;
    s32 *brightness = &screenFlags.brightness;
    s32 ret = 0;
    s32 level = w->level;

    *brightness = level >> 12;
    w->level = level + w->speed;
    if (w->level >= 0) {
        *brightness = 0;
        effwk_del(work, index);
        ret = 1;
    }
    return ret;
}

// eff_white_out_init(long) (0x0209b9cc): adds a white out entry from 0 upwards.
void eff_white_out_init(s32 speed) {
    EffWork *work;

    screenResources.effCount = 0;
    work = effwk_add();
    work->kind = 6;
    work->level = 0;
    work->speed = speed;
    screenFlags.brightness = work->level >> 12;
}

// Advances the white out; removes the entry once the level reaches 1.0.
int eff_white_out(void *work, s32 index) {
    EffWork *w = (EffWork *)work;
    s32 *brightness = &screenFlags.brightness; // local pointer: keeps the global's address in its own register
    s32 ret = 0;
    s32 level = w->level;

    *brightness = level >> 12;
    w->level = level + w->speed;
    if (w->level >= 0x10000) {
        *brightness = 16;
        effwk_del(work, index);
        ret = 1;
    }
    return ret;
}

// eff_white_in_init(long) (0x0209ba50): adds a white in entry from 0x10000 downwards.
void eff_white_in_init(s32 speed) {
    EffWork *work;

    screenResources.effCount = 0;
    work = effwk_add();
    work->kind = 7;
    work->level = 0x10000;
    work->speed = -speed;
    screenFlags.brightness = work->level >> 12;
}

// Advances the white in; removes the entry once the level reaches 0.
int eff_white_in(void *work, s32 index) {
    EffWork *w = (EffWork *)work;
    s32 *brightness = &screenFlags.brightness; // local pointer: keeps the global's address in its own register
    s32 ret = 0;
    s32 level = w->level;

    *brightness = level >> 12;
    w->level = level + w->speed;
    if (w->level <= 0) {
        *brightness = 0;
        effwk_del(work, index);
        ret = 1;
    }
    return ret;
}

// subTaskEffect() (0x0209bad8): runs every effect in the table at effWorks (count in effCount). An effect
// that finishes (its step returns non-zero) has removed itself, so the index only advances while the result is 0.
void subTaskEffect(void) {
    s32 done = 0;
    s32 index = 0;

    if (effCount > 0) {
        EffWork *table = (EffWork *)effWorks;

        do {
            EffWork *work = &table[index];

            switch (work->kind) {
            case 0:
                effwk_del(work, index);
                done = 1;
                break;
            case 1:
                done = eff_cut_out(work, index);
                break;
            case 2:
                done = eff_cut_in(work, index);
                break;
            case 3:
                done = eff_fade_out(work, index);
                break;
            case 4:
                done = eff_fade_in(work, index);
                break;
            case 5:
                done = eff_fade_in2(work, index);
                break;
            case 6:
                done = eff_white_out(work, index);
                break;
            case 7:
                done = eff_white_in(work, index);
                break;
            }
            if (done == 0) {
                index++;
            }
        } while (index < effCount);
    }
}
