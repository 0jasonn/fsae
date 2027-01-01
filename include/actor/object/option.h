#ifndef ACTOR_OBJECT_OPTION_H
#define ACTOR_OBJECT_OPTION_H

// Option panel screen (module option): shared state of the panel actors at 0x0205c03c..0x0205c3bb.
#include "engine/functions.h"
#include "global.h"
#include "engine/language.h"

// Panel actor fields (file-local overlay of the copy actor)
typedef struct Vars_Option {
    /* 00 */ u8 unk_00[0x60];
    /* 60 */ u16 animBounds[2]; // bounds passed to ObjAnimMoveSet: x, then the second value
    /* 64 */ u8 patSelect;      // 0 or 1, added to patBase for unk_21
    /* 65 */ u8 patBase;        // pattern offset from copy_pattern_table
} Vars_Option;

#include "engine/effect_state.h"
#include "engine/display_state.h"
extern u32 option_resourceIds[];                   // resource ids, indexed by effectState.panelPhase

void open_idle(Entity *e);      // 0x0205c08c
void copy_appear(Entity *e);    // 0x0205c204
void langCursor(Entity *e);     // 0x0205c7b0
void option_dialog(Entity *e);  // 0x0205c84c
void miniPanelPatSet(Entity *e);
// Option panel helper at 0x0205c770 (star_adjust): places the star marker (effectState.star) at e + (a, b).
void star_adjust(Entity *e, s16 a, s16 b);

#endif
