/* Bookmarks (app/src/bookmarks.c deserialize_Bookmarks): bookmarks.ini (TOML-like) as brought in
   by a user-data import or the sync service. Built against the clagrange (TUI) objects; fixture
   in tui_fixture.h. Bookmark code looks parents up in the app-global set (bookmarks_App()), so
   each input is loaded into a fresh app-global set, which is replaced by a new empty one after.
   Input: byte0 bit0 selects the import method (all / if-missing); the rest is the file. The file
   is loaded twice into the same set so the second load exercises the merge path. */
#include "tui_fixture.h"
#include <the_Foundation/buffer.h>

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    tuiFixtureInit_();
    if (size < 1) return -1;
    const enum iImportMethod method = (data[0] & 1) ? ifMissing_ImportMethod : all_ImportMethod;
    iBeginCollect();
    iBlock *src = newData_Block(data + 1, size - 1);
    delete_Bookmarks(app_.bookmarks);
    iBookmarks *bm = app_.bookmarks = new_Bookmarks();
    for (int pass = 0; pass < 2; pass++) {
        iBuffer *buf = new_Buffer();
        open_Buffer(buf, src);
        deserialize_Bookmarks(bm, stream_Buffer(buf), pass ? method : all_ImportMethod);
        iRelease(buf);
    }
    list_Bookmarks(bm, NULL, NULL, NULL);
    iBuffer *out = new_Buffer();
    openEmpty_Buffer(out);
    serialize_Bookmarks(bm, stream_Buffer(out));
    iRelease(out);
    delete_Bookmarks(bm);
    app_.bookmarks = new_Bookmarks();
    delete_Block(src);
    iEndCollect();
    return 0;
}
