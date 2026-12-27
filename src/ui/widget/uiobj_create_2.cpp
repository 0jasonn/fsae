#include "engine/functions.h"
#include "ui/widget/res_player_pool.h"
#include "ui/widget/uiobj_create.h"
#include "ui/widget/rect_create_2.h"

// uiobj_create_2: the remaining create helpers of the UI object types in the menu/cursor families
// (0x020bcd34, 0x020bcd60, 0x020bcd8c, 0x020bcdb8, 0x020bcde4, 0x020be128).
// Each one allocates its record from the heap in the first word of holder, returns NULL when the allocation fails and
// otherwise returns the object initialised in place.

void *ManualTocPanel_create(void *holder) {
    void *obj = NNS_FndAllocFromAllocator(*(void **)holder, 0xb0);
    if (obj == NULL) {
        goto null;
    }
    if (obj == NULL) {
        return obj;
    }
    return ManualTocPanel_init(obj);
null:
    return NULL;
}

void *Page_create(void *holder) {
    void *obj = NNS_FndAllocFromAllocator(*(void **)holder, 0x20);
    if (obj == NULL) {
        goto null;
    }
    if (obj == NULL) {
        return obj;
    }
    return Page_init(obj);
null:
    return NULL;
}

void *ScrollIndicator_create(void *holder) {
    void *obj = NNS_FndAllocFromAllocator(*(void **)holder, 0x24);
    if (obj == NULL) {
        goto null;
    }
    if (obj == NULL) {
        return obj;
    }
    return ScrollIndicator_init((ScrollIndicator *)obj);
null:
    return NULL;
}

void *PageHeaderPanel_create(void *holder) {
    void *obj = NNS_FndAllocFromAllocator(*(void **)holder, 0x24);
    if (obj == NULL) {
        goto null;
    }
    if (obj == NULL) {
        return obj;
    }
    return PageHeaderPanel_init(obj);
null:
    return NULL;
}

void *ResPlayerPool_create(void *holder) {
    void *obj = NNS_FndAllocFromAllocator(*(void **)holder, 0x3034);
    if (obj == NULL) {
        goto null;
    }
    if (obj == NULL) {
        return obj;
    }
    return ResPlayerPool_init(obj);
null:
    return NULL;
}

