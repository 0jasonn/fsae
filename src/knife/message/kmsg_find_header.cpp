#include "knife/message/kmsgreader.h"
namespace Knife { namespace Message {
const TextHeader *KMsgFileReader::findTextHeaderByTextID(u32 id) const {
    int lo = 0;
    int hi = data->textCount - 1;
    int mid = (lo + hi) / 2;

    while (lo <= hi) {
        if (id == body[mid].id) return &body[mid];
        if (id < body[mid].id) hi = mid - 1;
        else lo = mid + 1;
        mid = (lo + hi) / 2;
    }
    return 0;
}
} }

