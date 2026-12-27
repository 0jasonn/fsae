#include "engine/functions.h"
#include "actor/object/set02.h"
#include "global.h"
#include "engine/irq.h"
#include "engine/display_state.h"
#include "engine/effect_state.h"
#include "engine/language.h"

// Set object 2 (module set02): decoration sprites of menu screens; types 0x17 and up are the connect screen sprites.

// Runs the connect screen sprite for types 0x17 and up, else the handler of the current action.
void Set02(Entity *e) {
    if (e->type >= 0x17) {
        set02_typeActions[e->type - 0x17](e);
    } else {
        set02_actions[e->action](e);
    }
}

// set02_init, 0x0205a0d0: shows the actor, takes its position, speed and sprite bits from the setup table of its type.
// Types 8 and 9 start at a random place instead (the initial y goes to subtimer); type2 != 0 shifts x by 0x100.
void set02_init(Entity *e) {
    Set02Setup *setup;
    e->spriteSettings.draw = 2;
    e->direction = 8;
    e->action++;
    InitAnimationForceUpdate(e, e->type);
    setup = &set02_setupTable[e->type];
    e->x.HALF.HI = setup->x;
    e->y.HALF.HI = setup->y;
    e->speed = setup->speed;
    e->spriteSettings.drawList = setup->bitsA;
    e->spriteSettings.oamPriority = setup->bitsB;
    if ((u8)(e->type + 0xf8) <= 1) {
        e->x.HALF.HI = Random() & 0xff;
        e->y.HALF.HI = (Random() & 0x1f) + 0x70;
        e->subtimer = e->y.HALF.HI;
        e->timer = Random() & 0xf;
    }
    if (e->type2 != 0) {
        e->x.HALF.HI += 0x100;
    }
}

extern const s8 set02_bobOffsets[]; // vertical bob table, indexed by timer & 0xf

// Moves by type: 0, 1 and 22 stay on their background and go on restoreFlag; 2 to 7 drift right and wrap around; 8 and
// 9 fly across bobbing, now and then play animation 0x15 and disappear.
void set02_move(Entity *e) {
    switch (e->type) {
    case 0:
        e->x.HALF.HI = 0x58 - displayState.bg[1].scrollX;
        e->y.HALF.HI = 0x3c - displayState.bg[1].scrollY;
        if (effectState.restoreFlag != 0) {
            PutObjWork(e);
        }
        break;
    case 1:
        e->x.HALF.HI = 0x58 - displayState.bg[0].scrollX;
        e->y.HALF.HI = 0x3c - displayState.bg[0].scrollY;
        if (languageIndex == 0) {
            e->x.HALF.HI += 3;
        }
        if (effectState.restoreFlag != 0) {
            PutObjWork(e);
        }
        break;
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
        MoveDir(e);
        if (e->x.HALF.HI > 0x130) {
            e->x.HALF.HI = -0x40;
        }
        break;
    case 7:
        MoveDir(e);
        if (e->x.HALF.HI > 0x180) {
            e->x.HALF.HI = -0x80;
        }
        break;
    case 8:
    case 9:
        UpdateAnimationSingleFrame(e);
        MoveDir(e);
        if (e->x.HALF.HI > 0x100) {
            e->x.HALF.HI = -(Random() & 0x3f) - 0x10;
            e->y.HALF.HI = (Random() & 0x1f) + 0x70;
            e->subtimer = e->y.HALF.HI;
            e->speed = (Random() & 0xf) + 0x20;
            e->unk_16 = 0;
            e->spriteSettings.draw = 2;
            e->timer = Random() & 0xf;
            InitAnimationForceUpdate(e, e->type);
        }
        if (e->unk_16 == 0) {
            if ((Random() & 0x3ff) == 0xd) {
                InitAnimationForceUpdate(e, 0x15);
                e->unk_16 = 1;
            }
        } else if (e->frame == 0x80) {
            e->spriteSettings.draw = 0;
            e->x.HALF.HI = 0x100;
        }
        e->y.HALF.HI = e->subtimer + set02_bobOffsets[e->timer & 0xf];
        if ((frameState.frameCount & 0x1f) == 0) {
            e->timer++;
        }
        break;
    case 22:
        if (languageIndex != 0) {
            e->y.HALF.HI = 9;
        }
        if (effectState.restoreFlag != 0) {
            PutObjWork(e);
        }
        break;
    }
}
