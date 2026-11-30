# NULL dereference in the_Foundation XML parser on invalid UTF-8

`translateAtomXml_Builtin` → `parse_XmlDocument` (`lib/the_Foundation/src/xml.c:83`
`advance_XmlParser_`) → `next_StringConstIterator` (`string.c:1161`). On an invalid UTF-8
sequence `u8_next()` returns NULL while `iter.value` stays non-zero (U+FFFD), so the next advance
calls `u8_next(NULL)` → SEGV in `u8_strmbtouc`. Any Atom feed served with a non-UTF-8 byte reaches it.

`fuzz_atom` skips non-UTF-8 inputs so it explores the feed translation instead of rediscovering
this crash on nearly every mutation. Reproduce with an unfiltered build of the harness on `crash.xml`.
