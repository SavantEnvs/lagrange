# Infinite loop in the_Foundation XML header parsing

`parse_XmlDocument` (`lib/the_Foundation/src/xml.c:444`) loops `while (tokenType != headerClose_XmlToken)`.
Inside a tag, `nextToken_XmlParser_` returns `none_XmlToken` *without advancing* on any character it
does not tokenize (a digit, `-`, `.`, ...) and at end of input, so an `<?xml` header that is
unterminated (`hang.xml`) or contains such a character spins forever. A feed served with a malformed
header hangs the feed refresher.

`fuzz_atom` skips such inputs (`headerTerminates_`) so the Atom translation stays explorable.
