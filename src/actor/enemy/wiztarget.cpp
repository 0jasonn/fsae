#include "engine/functions.h"
#include "engine/player.h"
#include "knife/message/knife_message.h"
#include "global.h"
#include "types.h"

// Functions in this file (module wiz, the Wizzrobe target choice):
//   WizGetTarget (0x0203ca40)

extern const u8 wiz_targetChoices[]; // three rows of eight choices (one row per player count), indexed by (count - 1) * 8

// WizGetTarget(OBJ_WORK_*): sorts the players by health (bubble passes depending on the player count), picks one of
// them with a random choice, falls back to the aim player when it is dead or flagged, and turns the actor towards it.
void WizGetTarget(Entity *e) {
    Entity *a;
    Entity *b;
    Entity *c;
    Entity *d;
    Entity *swap;
    u8 choice;

    a = playerWork[0].entity;
    b = playerWork[1].entity;
    c = playerWork[2].entity;
    d = playerWork[3].entity;
    if (gameState.playerCount == 2) {
        goto pass1;
    }
    if (gameState.playerCount == 3) {
        goto pass2;
    }
    if (gameState.playerCount != 4) {
        goto choose;
    }
    if (a->health > b->health) { swap = a; a = b; b = swap; }
    if (b->health > c->health) { swap = b; b = c; c = swap; }
    if (c->health > d->health) { swap = c; c = d; d = swap; }
pass2:
    if (a->health > b->health) { swap = a; a = b; b = swap; }
    if (b->health > c->health) { swap = b; b = c; c = swap; }
pass1:
    if (a->health > b->health) { swap = a; a = b; b = swap; }
choose:
    choice = wiz_targetChoices[(gameState.playerCount - 1) * 8 + (Random() & 7)];
    if (choice == 1) {
        goto pickB;
    }
    if (choice == 2) {
        goto pickC;
    }
    if (choice != 3) {
        e->child = a;
    } else {
        e->child = d;
    }
    goto checkChild;
pickB:
    e->child = b;
    goto checkChild;
pickC:
    e->child = c;
checkChild:
    if (e->child->health == 0 || (playerKeysPrev[e->child->type] & 0x1000) != 0) {
        e->child = EmGetAimPl();
    }
    if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) == 0) {
        e->child = playerWork[Knife_Single_SinglePlay_GetInstance()[0]].entity;
    }
    e->direction = (GetFacingDirection(e, e->child) + 4) & 0x18;
}
