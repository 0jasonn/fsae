#include "global.h"
#include "types.h"
#include "sdk/pm/pm.h"

// Entries are added to the callback list at PMi_PreSleepCallbackList in front (priority -255) or to the list at PMi_PostSleepCallbackList at the
// end (priority 255); PM_InsertPreSleepCallback inserts into the list at PMi_PreSleepCallbackList with a caller-chosen priority.
void PM_PrependPreSleepCallback(void *item) {
    PMi_InsertList(&PMi_PreSleepCallbackList, item, -255, 1);
}

// Adds a callback entry at the end of the post-sleep list (priority 255).
void PM_AppendPostSleepCallback(void *item) {
    PMi_InsertList(&PMi_PostSleepCallbackList, item, 255, 0);
}

// Inserts a callback entry into the pre-sleep list with the given priority.
void PM_InsertPreSleepCallback(void *item, s32 priority) {
    PMi_InsertList(&PMi_PreSleepCallbackList, item, priority, 0);
}
