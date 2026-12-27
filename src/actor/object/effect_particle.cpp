#include "engine/functions.h"
#include "global.h"
#include "actor/object/ss.h"
#include "engine/objaffine.h"

// Particle effect (module effect_particle): particles that circle on ellipses, one size and speed per type2.

// Action table of effect_particle, effectParticleTable
extern const EntityFunc effectParticleTable[];

// Runs the handler of the current action.
void effect_particle(Entity *e) {
    effectParticleTable[e->action](e);
}

// Starts animation type and clears the frame counter of type2.
void effect_particle_init(Entity *e) {
    u8 action = e->action;

    e->action = action + 1;
    e->spriteSettings.drawList = 3;
    e->spriteSettings.oamPriority = 1;
    e->timer = 0;
    e->subtimer = 0;
    InitAnimationForceUpdate(e, e->type);
    effectPhaseTable[e->type2] = 0;
}

typedef struct ParticleTab8 { s32 v[8]; } ParticleTab8;
typedef struct ParticleTab10 { s32 v[10]; } ParticleTab10;
typedef struct ParticleTab12 { s32 v[12]; } ParticleTab12;
extern const ParticleTab8 particleSpeedTable;     // particleSpeedTable
extern const ParticleTab10 particleXDivTable;     // particleXDivTable
extern const ParticleTab10 particleYDivTable;     // particleYDivTable
extern const ParticleTab12 particleXBaseTable;    // particleXBaseTable
extern const ParticleTab12 particleYBaseTable;    // particleYBaseTable

// Moves the particle along its ellipse (centre, radii and angle speed from the tables of type2) and removes it after
// about 0x400 frames.
void effect_particle_move(Entity *e) {
    int kind;
    int kindForY;
    int off;
    e->spriteIndex = 0xb0;
    e->spriteSettings.basePalette = 6;
    e->spriteSettings.palette = e->spriteSettings.basePalette;
    ParticleTab8 speedTab = particleSpeedTable;
    kind = e->type2;
    e->timer = e->timer + (u8)speedTab.v[kind];
    off = ((u16)(e->timer * 255) >> 4) * 2;
    ParticleTab12 xBaseTab = particleXBaseTable;
    ParticleTab12 yBaseTab = particleYBaseTable;
    ParticleTab10 xDivTab = particleXDivTable;
    ParticleTab10 yDivTab = particleYDivTable;

    e->x.HALF.HI = xBaseTab.v[kind] + 0x12 + sinCosTable[off + 1] / xDivTab.v[kind];
    kindForY = e->type2;
    e->y.HALF.HI = yBaseTab.v[kindForY] + 8 + sinCosTable[off] / yDivTab.v[kindForY];
    e->spriteSettings.draw = 1;
    e->y.HALF.HI += 9;
    UpdateAnimationSingleFrame(e);
    if (effectPhaseTable[e->type2]++ > 0x400) {
        PutObjWork(e);
    }
}
