#ifndef ACTOR_OBJECT_TAMA_MAIN_H
#define ACTOR_OBJECT_TAMA_MAIN_H

// The main functions of the tama objects (bullets, thrown and carried things).

#include "engine/functions.h"
#include "actor/object/tama0f_contact.h"

void Tama00(Entity *e);
void Tama01(Entity *e);
void Tama03(Entity *e);
void Tama04(Entity *e);
void Tama06(Entity *e);
void Tama07(Entity *e);
void Tama08(Entity *e);
void Tama09(Entity *e);
void Tama0a(Entity *e);
void Tama0b(Entity *e);
void Tama0c(Entity *e);
void Tama0d(Entity *e);
void Tama0e(Entity *e);
void tama10_dispatch(Entity *e);
void Tama11(Entity *e);

extern "C" {
void Tama02(Entity *e);
void Tama05(Entity *e);
}

extern const EntityFunc tamaMainTable[]; // by objId, called by TamaMain (gba/gba_misc.s)

#endif
