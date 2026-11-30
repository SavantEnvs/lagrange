/* URL handling (lib/core/src/gmutil.c): every link in a fetched page is split, resolved against
   the page URL, canonicalised and punycode-encoded before use. Input: "<base>\n<link>"; without a
   newline the whole input is the link and the base is fixed. */
#include "common.h"
#include <lagrange/gmutil.h>
#include <string.h>

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    lagrangeFuzzInit_();
    iBeginCollect();
    const char *nl = memchr(data, '\n', size);
    iString *base, *rel;
    if (nl) {
        base = newBlock_String(collect_Block(newData_Block(data, (size_t)(nl - (const char *) data))));
        rel = newBlock_String(collect_Block(newData_Block(nl + 1, size - (size_t)(nl + 1 - (const char *) data))));
    }
    else {
        base = newCStr_String("gemini://example.org/dir/page.gmi?q#frag");
        rel = newBlock_String(collect_Block(newData_Block(data, size)));
    }
    iUrl parts;
    init_Url(&parts, base);
    port_Url(&parts);
    init_Url(&parts, rel);
    urlHost_String(rel);
    urlUser_String(rel);
    urlDirectory_String(rel);
    urlThemeSeed_String(rel);
    isLikelyUrl_String(rel);
    const iString *abs = absoluteUrl_String(base, rel);
    iString *work = copy_String(abs);
    punyEncodeUrlHost_String(work);
    stripDefaultUrlPort_String(work);
    canonicalUrl_String(work);
    urlFragmentStripped_String(work);
    urlQueryStripped_String(work);
    withSpacesEncoded_String(work);
    iString *local = localFilePathFromUrl_String(work);
    delete_String(local);
    iString *dec = urlDecode_String(rel);
    delete_String(dec);
    iString *enc = urlEncode_String(rel);
    delete_String(enc);
    delete_String(work);
    delete_String(rel);
    delete_String(base);
    iEndCollect();
    return 0;
}
