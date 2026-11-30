/* Tinylog feeds (app/src/tinylog.c parse_Tinylog): feeds.c fetches remote tinylog pages and parses
   their author/avatar headers and "## <timestamp>" entries. Input: the fetched page (gemtext). */
#include "common.h"
#include "tinylog.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    lagrangeFuzzInit_();
    iBeginCollect();
    iString *src = newBlock_String(collect_Block(newData_Block(data, size)));
    iString *url = newCStr_String("gemini://example.org/~user/tinylog.gmi");
    iTinylog *log = new_Tinylog();
    parse_Tinylog(log, src, url);
    if (size_Array(&log->entries) > 0) {
        const iTinylogEntry *e = constAt_Array(&log->entries, 0);
        findStamp_Tinylog(log, &e->stamp);
        iString *s = format_TinylogStamp(&e->stamp);
        findEntry_Tinylog(log, s);
        delete_String(s);
    }
    delete_Tinylog(log);
    delete_String(url);
    delete_String(src);
    iEndCollect();
    return 0;
}
