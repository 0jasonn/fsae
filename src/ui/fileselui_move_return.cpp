#include "ui/fileselui_move.h"

extern "C" void CARD_LockBackup(void *self) {
    fileSelUIView_move(self, 2);
}
