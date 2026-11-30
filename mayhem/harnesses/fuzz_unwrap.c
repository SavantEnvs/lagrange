/* Paragraph unwrapping (lib/core/src/builtin.c unwrapParagraphs_Builtin): hard-wrapped
   text/plain or text/gemini bodies from a server are re-flowed by regexp heuristics.
   Input: byte0 selects the MIME type; the rest is the response body. */
#include "common.h"
#include <lagrange/builtin.h>

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    lagrangeFuzzInit_();
    if (size < 1) return -1;
    static const char *mimes[] = { "text/plain", "text/gemini", "text/markdown", "text/plain; charset=utf-8" };
    iBeginCollect();
    iString *mime = newCStr_String(mimes[data[0] % 4]);
    iString *url = newCStr_String("gemini://example.org/text.txt");
    iBlock *src = newData_Block(data + 1, size - 1);
    iBlock *out = unwrapParagraphs_Builtin(mime, src, url);
    delete_Block(out);
    delete_Block(src);
    delete_String(url);
    delete_String(mime);
    iEndCollect();
    return 0;
}
