/* Document parsing + layout (app/src/gmdocument.c setSource_GmDocument): every page a server
   returns (gemtext, markdown or plain text) is parsed (gmdoc/parser.c, markdown.c) and laid out
   (layout.c, typesetter.c, text wrapping in render/text_terminal.c + text_simple.c) at the view
   width. Built against the clagrange (TUI) objects.
   Fixture: tui_fixture.h (set up once, read-only after); each input gets a new document.
   Input: byte0 picks the source format and URL scheme, byte1 the layout width (narrow widths
   included, which is where wide glyphs meet the wrap limit); the rest is the page source. */
#include "tui_fixture.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    tuiFixtureInit_();
    if (size < 2) return -1;
    static const enum iSourceFormat formats[] = { gemini_SourceFormat, markdown_SourceFormat,
                                                  plainText_SourceFormat };
    static const char *urls[] = { "gemini://example.org/page.gmi", "gemini://example.org/README.md",
                                  "gemini://example.org/notes.txt", "gopher://example.org/0/x" };
    const enum iSourceFormat fmt = formats[data[0] % 3];
    const int width = 1 + data[1] % 120;
    iBeginCollect();
    iString *src = newBlock_String(collect_Block(newData_Block(data + 2, size - 2)));
    iString *url = newCStr_String(urls[(data[0] >> 2) % 4]);
    iGmDocument *doc = new_GmDocument();
    setUrl_GmDocument(doc, url);
    setFormat_GmDocument(doc, fmt);
    iGmDocumentMetrics m;
    memset(&m, 0, sizeof(m));
    m.width = m.canvasWidth = m.singleColumnWidth = width;
    m.maxContentWidth = m.singleColumnMaxContentWidth = width * 2;
    setSource_GmDocument(doc, src, &m, final_GmDocumentUpdate);
    size_GmDocument(doc);
    title_GmDocument(doc);
    iRelease(doc);
    delete_String(url);
    delete_String(src);
    iEndCollect();
    return 0;
}
