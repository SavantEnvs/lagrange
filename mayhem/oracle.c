/* Known-answer driver for mayhem/test.sh: runs lib/core's URL resolution, Gopher menu conversion,
   Atom feed translation and paragraph unwrapping on fixed inputs and prints the results; test.sh
   diffs the output against mayhem/oracle.expected. Built with normal flags by build.sh. */
#include <the_Foundation/block.h>
#include <the_Foundation/garbage.h>
#include <the_Foundation/string.h>
#include <lagrange/builtin.h>
#include <lagrange/core.h>
#include <lagrange/lang.h>
#include <lagrange/resources.h>

extern const unsigned char lagrangeResources[];
extern const size_t lagrangeResources_size;
#include <lagrange/gmutil.h>
#include <lagrange/gopher.h>
#include <stdio.h>

static void url_(const char *base, const char *rel) {
    iString *b = newCStr_String(base), *r = newCStr_String(rel);
    iString *abs = copy_String(absoluteUrl_String(b, r));
    printf("abs: %s\n", cstr_String(abs));
    punyEncodeUrlHost_String(abs);
    printf("puny: %s\n", cstr_String(abs));
    printf("canon: %s\n", cstr_String(canonicalUrl_String(abs)));
    delete_String(abs); delete_String(r); delete_String(b);
}

static void gopher_(const char *url, const char *resp) {
    iString meta, u; iBlock body;
    init_String(&meta); init_Block(&body, 0); initCStr_String(&u, url);
    iGopher g; init_Gopher(&g);
    g.meta = &meta; g.output = &body;
    open_Gopher(&g, &u);
    iBlock *data = newCStr_Block(resp);
    processResponse_Gopher(&g, data);
    checkFormat_Gopher(&g);
    printf("gopher meta: %s\n---\n%s---\n", cstr_String(&meta), cstr_Block(&body));
    delete_Block(data); deinit_Gopher(&g); deinit_String(&u); deinit_Block(&body); deinit_String(&meta);
}

static void builtin_(int atom, const char *mime, const char *src) {
    iString *m = newCStr_String(mime), *u = newCStr_String("gemini://example.org/x");
    iBlock *s = newCStr_Block(src);
    iBlock *out = atom ? translateAtomXml_Builtin(m, s, u) : unwrapParagraphs_Builtin(m, s, u);
    printf("%s:\n---\n%s---\n", atom ? "atom" : "unwrap", out ? cstr_Block(out) : "(null)");
    delete_Block(out); delete_Block(s); delete_String(u); delete_String(m);
}

int main(void) {
    init_Foundation();
    init_Core();
    iBlock *res = newData_Block(lagrangeResources, lagrangeResources_size);
    if (!initData_Resources(res)) { fprintf(stderr, "resources failed\n"); return 1; }
    init_Lang();
    iBeginCollect();
    url_("gemini://example.org/dir/sub/page.gmi", "../other/a b.gmi?x=1#f");
    url_("gemini://example.org/dir/", "//Käse.example/Path/");
    url_("gopher://host.example:70/1/menu", "/0/file.txt");
    url_("gemini://example.org/", "gemini://EXAMPLE.org:1965/./a/../b");
    gopher_("gopher://example.org/1/",
            "iWelcome\tfake\t(NULL)\t0\r\n1Sub menu\t/sub\texample.org\t70\r\n"
            "0Readme\t/readme.txt\texample.org\t70\r\nhWeb\tURL:https://example.com/\texample.org\t70\r\n.\r\n");
    gopher_("gopher://example.org/0/readme.txt", "Plain text line\r\n.\r\n");
    builtin_(1, "application/atom+xml",
             "<?xml version=\"1.0\" encoding=\"utf-8\"?>\n"
             "<feed xmlns=\"http://www.w3.org/2005/Atom\"><title>Example Feed</title>"
             "<subtitle>Things</subtitle>"
             "<entry><title>First post</title><link href=\"gemini://example.org/1.gmi\"/>"
             "<updated>2024-03-05T10:00:00Z</updated></entry>"
             "<entry><title>Second</title><link href=\"gemini://example.org/2.gmi\"/>"
             "<updated>2024-04-01T08:30:00Z</updated></entry></feed>\n");
    builtin_(0, "text/plain",
             "This is a hard\nwrapped paragraph of\ntext.\n\nSecond paragraph\nhere.\n");
    iEndCollect();
    deinit_Core();
    deinit_Foundation();
    return 0;
}
