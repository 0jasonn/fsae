#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "engine/console_io.h"

// Tail call to Stub_0200b128 (dsd name Forward_0200b10c).
void Stub_0200b128(void);

void Forward_0200b10c(void) {
    Stub_0200b128();
}

// Empty functions (dsd names Stub_0200b118, Stub_0200b11c, Stub_0200b128) and one that returns 0 (Stub_0200b120).
void Stub_0200b118(const u8 *data) {
}

void Stub_0200b11c(const u8 *data) {
}

int Stub_0200b120(void) {
    return 0;
}

void Stub_0200b128(void) {
}
