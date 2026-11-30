/* Atom feed translation (lib/core/src/builtin.c translateAtomXml_Builtin): a server's
   application/atom+xml response is parsed with the_Foundation's XML parser and rendered as a
   gemtext feed index. Input: the raw XML response body. */
#include "common.h"
#include <lagrange/builtin.h>
#include <unistr.h>
#include <ctype.h>
#include <string.h>

/* Known finding (mayhem/fuzz_atom/known-findings/xml-header-hang): parse_XmlDocument loops
   forever on an "<?" header that is unterminated or holds a character its in-tag tokenizer does not
   know (nextToken_XmlParser_ returns none_XmlToken without advancing, and the header loop waits for
   headerClose_XmlToken). Mirrors that tokenizer over the header and reports whether the parser would
   terminate; inputs without a header are unaffected. Conservative: any non-ASCII byte -> reject. */
static int headerTerminates_(const uint8_t *d, size_t n) {
    size_t i = 0;
    const uint8_t *nul = memchr(d, 0, n);
    if (nul) n = (size_t) (nul - d); /* the parser's iterator stops at NUL */
    for (;;) { /* skipSpace_XmlParser_: whitespace and comments */
        while (i < n && isspace(d[i])) i++;
        if (i + 4 <= n && !memcmp(d + i, "<!--", 4)) {
            size_t j = i + 1; /* the parser looks for "-->" from the next char on */
            while (j + 3 <= n && memcmp(d + j, "-->", 3)) j++;
            if (j + 3 > n) return 1; /* unterminated comment: parser reaches the end */
            i = j + 3;
            continue;
        }
        break;
    }
    if (i < n && d[i] >= 0x80) return 0;
    if (!(i + 2 <= n && d[i] == '<' && d[i + 1] == '?')) return 1;
    i += 2;
    for (;;) {
        while (i < n && isspace(d[i])) i++;
        if (i >= n || d[i] >= 0x80) return 0;
        if (i + 2 <= n && d[i] == '?' && d[i + 1] == '>') return 1;
        if (isalpha(d[i])) {
            while (i < n && (isalnum(d[i]) || d[i] == ':')) i++;
        }
        else if (d[i] == '=') {
            i++;
        }
        else if (d[i] == '"' || d[i] == '\'') {
            const uint8_t q = d[i++];
            while (i < n && d[i] != q) i++;
            if (i >= n) return 0;
            i++;
        }
        else {
            return 0;
        }
    }
}

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    /* Known finding (mayhem/fuzz_atom/known-findings/xml-invalid-utf8): the_Foundation's XML
       parser dereferences NULL on the first invalid UTF-8 sequence (u8_next() returns NULL and
       next_StringConstIterator keeps going). Almost every mutation hits it, so the target would
       only rediscover that one bug; feed well-formed UTF-8 so the Atom translation is explored. */
    if (u8_check(data, size) != NULL || !headerTerminates_(data, size)) {
        return 0;
    }
    lagrangeFuzzInit_();
    iBeginCollect();
    iString *mime = newCStr_String("application/atom+xml");
    iString *url = newCStr_String("gemini://example.org/feed.xml");
    iBlock *src = newData_Block(data, size);
    iBlock *out = translateAtomXml_Builtin(mime, src, url);
    delete_Block(out);
    delete_Block(src);
    delete_String(url);
    delete_String(mime);
    iEndCollect();
    return 0;
}
