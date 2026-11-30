/* Word hyphenation (lib/core/src/hyphenator.c), as the text layout uses it: the hyphenator is the
   app's own, built once from the bundled en-US TeX patterns (res/hyphen/en-us.txt, compiled into
   the resource pack; forLanguage_Hyphenator caches it, read-only afterwards). The patterns are
   never untrusted; the word is: it comes from document text (typesetter.c -> font.c).

   Input: the word as UTF-8. It is decoded into code points the way the layout decodes document
   text; inputs with invalid UTF-8 or more than maxWordLength_Hyphenator characters are rejected,
   since hyphenBreaks_WrapText (app/src/render/font.c) never passes a longer word. The breaks
   buffer is maxWordLength_Hyphenator bytes, as in hyphenate_WrapText. */
#include "common.h"
#include <lagrange/hyphenator.h>
#include <the_Foundation/string.h>
#include <string.h>

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    lagrangeFuzzInit_();
    const iHyphenator *h = forLanguage_Hyphenator(range_CStr("en"));
    if (!h) {
        __builtin_trap(); /* resource pack without hyphen/en-us.txt: a build bug, not an input */
    }
    iChar  word[maxWordLength_Hyphenator];
    size_t len = 0;
    const char *pos = (const char *) data, *end = pos + size;
    while (pos < end) {
        if (len == maxWordLength_Hyphenator) return -1;
        iChar ch;
        const int n = decodeBytes_MultibyteChar(pos, end, &ch);
        if (n <= 0) return -1;
        word[len++] = ch;
        pos += n;
    }
    uint8_t breaks[maxWordLength_Hyphenator];
    memset(breaks, 0, sizeof(breaks));
    hyphenate_Hyphenator(h, word, len, breaks);
    return 0;
}
