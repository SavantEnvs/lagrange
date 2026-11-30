/* Gopher/Finger response handling (lib/core/src/gopher.c): the bytes a gopher server sends are
   converted to gemtext (menus) or passed through (text, with "." terminator handling). Field
   setup mirrors gmrequest.c initGopher_GmRequest_/openGopher_GmRequest_.
   Input: byte0 selects the item type in the URL and gemini-styled rendering; byte1 splits the
   remaining response into two network chunks; the rest is the server response. */
#include "common.h"
#include <lagrange/gopher.h>

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    lagrangeFuzzInit_();
    if (size < 2) return -1;
    static const char *urls[] = {
        "gopher://example.org/1/dir", "gopher://example.org/0/file.txt",
        "gopher://example.org/7/search%09term", "gopher://example.org/h/page.html",
        "finger://example.org/user", "gopher://example.org/", "gopher://example.org/s/a.mp3",
        "gopher://example.org/9/bin",
    };
    const uint8_t sel = data[0];
    const size_t split = data[1];
    data += 2; size -= 2;
    iBeginCollect();
    iString meta, url;
    iBlock body;
    init_String(&meta);
    init_Block(&body, 0);
    initCStr_String(&url, urls[sel % (sizeof(urls) / sizeof(urls[0]))]);
    iGopher g;
    init_Gopher(&g);
    g.meta = &meta;
    g.output = &body;
    g.isGeminiStyled = (sel & 0x80) != 0;
    open_Gopher(&g, &url);
    if (!g.needQueryArgs) {
        const size_t first = split < size ? split : size;
        iBlock *a = newData_Block(data, first);
        iBlock *b = newData_Block(data + first, size - first);
        processResponse_Gopher(&g, a);
        processResponse_Gopher(&g, b);
        checkFormat_Gopher(&g);
        delete_Block(b);
        delete_Block(a);
    }
    deinit_Gopher(&g);
    deinit_String(&url);
    deinit_Block(&body);
    deinit_String(&meta);
    iEndCollect();
    return 0;
}
