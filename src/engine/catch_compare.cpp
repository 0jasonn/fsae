#include "engine/functions.h"
#include "global.h"
#include "types.h"

// Exception_CompareType (0x0200c594, provisional name): the runtime's exception type test. catchType is the mangled name of the handler's type
// (0 for catch(...)), throwType the mangled name of the thrown type; a thrown class pointer lists its base classes as
// "!name!offset!" entries. The base offset of the caught class is written to offsetResult.
s32 Exception_CompareType(void *throwType, u32 catchType, u32 *offsetResult) {
    const u8 *thrown = (const u8 *)throwType;
    const u8 *caught;

    *offsetResult = 0;
    caught = (const u8 *)catchType;
    if (catchType == 0) {
        return 1;
    }
    if (*(const u8 *)catchType == 'P') {
        caught++;
        if (*caught == 'V') {
            caught++;
        }
        if (*caught == 'K') {
            caught++;
        }
        if (*caught == 'v') {
            if (*thrown == 'P' || *thrown == '*') {
                return 1;
            }
        }
        caught = (const u8 *)catchType;
    }
    switch (*(const u8 *)throwType) {
    case '*':
    case '!':
        if (*thrown++ != *caught++) {
            return 0;
        }
        for (;;) {
            if (*thrown == *caught++) {
                if (*thrown++ == '!') {
                    u32 offset;

                    for (offset = 0; *thrown != '!';) {
                        offset = offset * 10 + *thrown++ - '0';
                    }
                    *offsetResult = offset;
                    return 1;
                }
            } else {
                while (*thrown++ != '!') {
                }
                while (*thrown++ != '!') {
                }
                if (*thrown == 0) {
                    return 0;
                }
                caught = (const u8 *)catchType + 1;
            }
        }
    }
    while ((*thrown == 'P' || *thrown == 'R') && *thrown == *caught) {
        thrown++;
        caught++;
        if (*caught == 'K') {
            if (*thrown == 'K') {
                thrown++;
            }
            caught++;
        }
        if (*thrown == 'K') {
            return 0;
        }
        if (*caught == 'V') {
            if (*thrown == 'V') {
                thrown++;
            }
            caught++;
        }
        if (*thrown == 'V') {
            return 0;
        }
    }
    for (; *thrown == *caught; thrown++, caught++) {
        if (*thrown == 0) {
            return 1;
        }
    }
    return 0;
}
