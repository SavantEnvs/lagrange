/* Gempub books (app/src/gempub.c): a .gpub (zip) fetched from a server or opened from disk is
   opened through the_Foundation's zip reader, its metadata.txt parsed, and cover and index pages
   generated. Built against the clagrange (TUI) objects; fixture in tui_fixture.h.
   Input: the archive bytes. */
#include "tui_fixture.h"
#include "gempub.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    tuiFixtureInit_();
    iBeginCollect();
    iBlock *blob = newData_Block(data, size);
    iString *url = newCStr_String("gemini://example.org/books/book.gpub");
    iString *mime = newCStr_String("application/gpub+zip");
    iGempub *g = openForContent_Gempub(blob, mime, url);
    if (g) {
        for (int p = 0; p < max_GempubProperty; p++) {
            property_Gempub(g, (enum iGempubProperty) p);
        }
        delete_String(coverPageSource_Gempub(g));
        delete_String(indexPageSource_Gempub(g));
        coverPageUrl_Gempub(g);
        indexPageUrl_Gempub(g);
        delete_Gempub(g);
    }
    delete_String(mime);
    delete_String(url);
    delete_Block(blob);
    iEndCollect();
    return 0;
}
