/* Shared app fixture for harnesses linked against the clagrange (TUI) objects, set up once:
   app preferences at their defaults and empty bookmark and visited lists (as startup.c sets them
   up on a first run), empty site/document rules loaded from a fresh, never-written directory, an
   empty UI root (only its theme palette is used; a document's URL re-seeds it, so it does not carry
   state between inputs), and a minimal current window that only carries the terminal text renderer
   and pixel ratio the layout reads (no terminal is opened). All of it is read-only afterwards
   except where noted by each harness. */
#pragma once
#include "../common.h"
#include "app.h"
#include "app/impl.h"
#include "bookmarks.h"
#include "gmdocument.h"
#include "ui/root.h"
#include "ui/window.h"
#include "render/text.h"
#include <lagrange/docprefs.h>
#include <lagrange/visited.h>
#include <lagrange/prefs.h>
#include <lagrange/sitespec.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static iWindow window_;
static iRoot   root_; /* holds the theme palette that setThemeSeed_GmDocument writes */
static char emptyDir_[512];

static void tuiFixtureInit_(void) {
    lagrangeFuzzInit_();
    if (window_.text) return;
    {
        init_Prefs(&app_.prefs);
        app_.bookmarks = new_Bookmarks(); /* empty: consulted for site icons */
        app_.visited   = new_Visited();   /* empty: consulted for link visit state */
        /* Site and document rules are resolved per page; load them (empty) from a fresh,
           never-written directory, like a first run of the app. */
        const char *tmp = getenv("TMPDIR");
        snprintf(emptyDir_, sizeof(emptyDir_), "%s/lgrdocXXXXXX", tmp && *tmp ? tmp : "/tmp");
        if (!mkdtemp(emptyDir_)) abort();
        init_SiteSpec(emptyDir_);
        init_ScopeRules(emptyDir_);
        memset(&window_, 0, sizeof(window_));
        window_.type       = popup_WindowType;
        window_.pixelRatio = 1.0f;
        window_.text       = new_Text(NULL, 1.0f);
        initCopy_DocPrefs(&window_.docPrefs, defaults_DocPrefs()); /* the active document prefs */
        initCopy_DocPrefs(&app_.activeDocPrefs, defaults_DocPrefs());
        setCurrent_Window(&window_);
        setCurrent_Root(&root_);
    }
}
