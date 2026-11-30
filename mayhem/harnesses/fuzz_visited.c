/* Visited-URL history (lib/core/src/visited.c deserialize_Visited, via listfile.c): visited.lst,
   which also arrives from a sync server or a user-data import. Input: byte0 bit0 selects
   merge-keeping-latest; the rest is the list file, loaded twice into a fresh set (the second load
   exercises the merge path) and then queried. Entries are filtered by age against the current
   time, as in the app. */
#include "common.h"
#include <lagrange/visited.h>
#include <the_Foundation/buffer.h>
#include <the_Foundation/ptrarray.h>

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    lagrangeFuzzInit_();
    if (size < 1) return -1;
    const iBool merge = data[0] & 1;
    iBeginCollect();
    iBlock *src = newData_Block(data + 1, size - 1);
    iVisited *v = new_Visited();
    for (int pass = 0; pass < 2; pass++) {
        iBuffer *buf = new_Buffer();
        open_Buffer(buf, src);
        deserialize_Visited(v, stream_Buffer(buf), pass ? merge : iFalse);
        iRelease(buf);
    }
    const iPtrArray *list = list_Visited(v, 10);
    if (size_PtrArray(list) > 0) {
        const iVisitedUrl *first = constAt_PtrArray(list, 0);
        containsUrl_Visited(v, &first->url);
        urlVisitTime_Visited(v, &first->url);
    }
    listMatching_Visited(v, "gemini://");
    listKept_Visited(v);
    iBuffer *out = new_Buffer();
    openEmpty_Buffer(out);
    serialize_Visited(v, stream_Buffer(out));
    iRelease(out);
    delete_Visited(v);
    delete_Block(src);
    iEndCollect();
    return 0;
}
