#include "engine/functions.h"
#include "global.h"
#include "knife/message/text_box_api.h"

// TextBox_LookupEntry (provisional name, TextBox_LookupEntry): maps value through the range entry. The kind halfword at +4
// selects the rule: 0 base at +0xc plus value - low (low at +0), 1 a halfword table at +0xc indexed by value - low, 2 a
// binary search of the count at +0xc (records of two halfwords, key then value, from +0xe); 0xffff for other kinds or
// when no key matches.
u32 TextBox_LookupEntry(NNSG2dFontCodeMap *entry, u32 value) {
    // One record of method 2
    struct CodePair {
        u16 code;
        u16 glyph;
    };
    u32 result;
    CodePair *first;
    CodePair *last;
    CodePair *mid;
    s32 index;
    u16 kind;

    result = 0xffff;
    kind = entry->method;
    switch (kind) {
    case 0:
        result = (u16)(entry->data[0] + (value - entry->first));
        break;
    case 1:
        result = entry->data[value - entry->first];
        break;
    case 2:
        first = (CodePair *)&entry->data[1];
        last = first + (entry->data[0] - 1);
        if (first <= last) {
            do {
                index = (last - first) / 2;
                mid = first + index;
                if (mid->code < value) {
                    first = mid + 1;
                } else if (value < mid->code) {
                    last = mid - 1;
                } else {
                    result = mid->glyph;
                    break;
                }
            } while (first <= last);
        }
        break;
    }
    return result;
}
