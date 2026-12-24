#ifndef GAME_EFF_H
#define GAME_EFF_H

#include "engine/functions.h"

// Effect work entry (16 bytes). The table is data_0217d190 with the count in data_0217d18c.
typedef struct EffWork {
    s32 kind;    // 0x00: 2 cut in, 3 fade out, 4 fade in, 6 white out, 7 white in
    s32 level;   // 0x04: 16.16 fixed point progress
    s32 unk_08;
    s32 speed;   // 0x0c: added to level every frame
} EffWork;

// Fixed point level word stored by the fade effects (level >> 12) and the state word in data_0217d23c + 0xf8.
extern s32 data_0217d18c;
extern u8 data_0217d190[];
extern u8 data_0217c23c[0x1000]; // work area up to data_0217d23c (read up to the word at +0xfe0)
#include "engine/screen_globals.h"
extern s32 data_0217d334;


EffWork *effwk_add(void);
void effwk_del(void *work, s32 index);
s32 eff_get_state(void); // state word cleared by the eff init functions
int eff_cut_out(void *work, s32 index);
void eff_cut_in_init(void);
int eff_cut_in(void *work, s32 index);
void eff_fade_out_init(s32 speed);
int eff_fade_out(void *work, s32 index);
void eff_fade_in_init(s32 speed);
int eff_fade_in(void *work, s32 index);
int eff_fade_in2(void *work, s32 index);
void eff_white_out_init(s32 speed);
int eff_white_out(void *work, s32 index);
void eff_white_in_init(s32 speed);
int eff_white_in(void *work, s32 index);

#endif
