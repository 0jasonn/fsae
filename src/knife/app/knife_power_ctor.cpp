#include "knife/app/knife_power.h"

extern u8 Knife_PowerManager_vtable[];

// Define the complete-object constructor entry explicitly to avoid an extra C2 variant.
void _ZN5Knife12PowerManagerC1Ev(Knife::PowerManager *self) {
    *(void **)self = Knife_PowerManager_vtable;
    self->active = 0;
    self->sleepLockCount = 0;
    self->lcdOnRequested = 1;
    self->lcdWasOn = 0;
    self->lidClosed = 0;
    self->lidJustClosed = 0;
    self->lidJustOpened = 0;
}
