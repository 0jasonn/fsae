#ifndef ACTOR_ENEMY_ENEMY_MAIN_H
#define ACTOR_ENEMY_ENEMY_MAIN_H

// The main functions of the enemies, and the tables of enemycommon.cpp and parse_type_bits.cpp that the assembly in
// src/gba reads.

#include "engine/functions.h"
#include "actor/enemy/em19.h"
#include "actor/enemy/em21_2.h"

void em00_main(Entity *e);
void Em01(Entity *e);
void em02_main(Entity *e);
void Em03(Entity *e);
void em04_main(Entity *e);
void em05_main(Entity *e);
void Em06(Entity *e);
void em07_main(Entity *e);
void em08_main(Entity *e);
void Em0a(Entity *e);
void Em0b(Entity *e);
void Em0c(Entity *e);
void Em0d(Entity *e);
void Em0e(Entity *e);
void em0f_main(Entity *e);
void Em13(Entity *e);
void Em14(Entity *e);
void Em15(Entity *e);
void Em16(Entity *e);
void Em17(Entity *e);
void Em18(Entity *e);
void Em1a(Entity *e);
void Em1b(Entity *e);
void Em1c(Entity *e);
void Em1d(Entity *e);
void em1e_main(Entity *e);
void Em1f(Entity *e);
void Em20(Entity *e);
void Em21(Entity *e);
void Em23(Entity *e);
void Em24(Entity *e);
void Em29(Entity *e);
void Em2a(Entity *e);
void Em2b(Entity *e);
void Em2c(Entity *e);
void Em2d(Entity *e);
void em2e_main(Entity *e);
void em2f_main(Entity *e);
void Em30(Entity *e);
void Enemy_RunHandlerTable(Entity *e);

extern const EntityFunc enemyMainTable[]; // by objId, called by EnemyMain (gba/gba_enemy.s)

// Ids (InitObjFromEntry, gba/gba_enemy.s) whose position in a placement entry does not count from the origin of the area,
// 0xffff at the end
extern const u16 absPosObjIds[];   // objects of kind 6
extern const u16 absPosEnemyIds[]; // enemies (kind 3)

#endif
