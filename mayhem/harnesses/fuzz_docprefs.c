/* Document-preference rules (lib/core/src/docprefs.c): document.ini / protocols.ini TOML, also
   brought in by importing another user's data, parsed by deserialize_ScopeRules and then resolved
   for a page. Input: byte0 picks the rule kind (base/scheme) and import method; the rest is the
   TOML source. The rule set is process-global, so it is re-initialised for every input from an
   empty, never-written directory (nothing is saved). SiteSpec (site rules, read during resolve) is
   initialised once over the same empty directory and only read. */
#include "common.h"
#include <lagrange/docprefs.h>
#include <lagrange/sitespec.h>
#include <stdlib.h>
#include <stdio.h>

static char emptyDir_[512];

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    lagrangeFuzzInit_();
    if (!emptyDir_[0]) {
        const char *tmp = getenv("TMPDIR");
        snprintf(emptyDir_, sizeof(emptyDir_), "%s/lgrdocprefsXXXXXX", tmp && *tmp ? tmp : "/tmp");
        if (!mkdtemp(emptyDir_)) abort();
        init_SiteSpec(emptyDir_);
    }
    if (size < 1) return -1;
    const enum iScopeRuleKind kind = (data[0] & 1) ? scheme_ScopeRuleKind : base_ScopeRuleKind;
    const enum iImportMethod method = (data[0] & 2) ? ifMissing_ImportMethod : all_ImportMethod;
    iBeginCollect();
    init_ScopeRules(emptyDir_);
    iString *src = newBlock_String(collect_Block(newData_Block(data + 1, size - 1)));
    deserialize_ScopeRules(kind, src, method);
    static const char *urls[] = { "gemini://example.org/dir/page.gmi", "gopher://example.org/1/",
                                  "spartan://example.org/", "file:///tmp/x.md" };
    static const char *mimes[] = { "text/gemini", "text/gophermenu", "text/plain", "text/markdown" };
    for (int i = 0; i < 4; i++) {
        iDocPrefs *p = new_DocPrefs();
        iString *u = newCStr_String(urls[i]), *m = newCStr_String(mimes[i]);
        resolveUrl_DocPrefs(p, u, m);
        delete_String(m);
        delete_String(u);
        delete_DocPrefs(p);
    }
    iString *out = new_String();
    serialize_ScopeRules(kind, out);
    delete_String(out);
    delete_String(src);
    deinit_ScopeRules();
    iEndCollect();
    return 0;
}
