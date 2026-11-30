/* Shared setup for the lagrange lib/core harnesses: the_Foundation + core are initialised once
   (process-global, read-only afterwards); each input runs inside its own garbage-collection scope
   so objects collected with collect_*() are freed per input. */
#pragma once
#include <the_Foundation/block.h>
#include <the_Foundation/garbage.h>
#include <the_Foundation/string.h>
#include <lagrange/core.h>
#include <lagrange/lang.h>
#include <lagrange/resources.h>

extern const unsigned char lagrangeResources[];
extern const size_t lagrangeResources_size;
#include <stdint.h>
#include <stddef.h>

static void lagrangeFuzzInit_(void) {
    static int done = 0;
    if (!done) {
        init_Foundation();
        init_Core();
        iBlock *res = newData_Block(lagrangeResources, lagrangeResources_size);
        initData_Resources(res); /* kept alive: the archive may reference it; embedded pack built by build.sh from app/po/en.po */
        init_Lang(); /* message table for UI strings in generated pages (no resource pack: ids pass through) */
        done = 1;
    }
}
