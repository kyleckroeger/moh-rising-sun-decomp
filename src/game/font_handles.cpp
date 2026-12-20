// AI-assisted GR8E69 reconstruction. See docs/Rendering.md.
#include "profile.h"
#include <vector>
#include "FontDriver.h"

extern "C" {
void *FONT_create(void *);
void FONT_destroy(void *);
void FONT_installdriver(FONTDRIVER *);
void FONT_installdriverextensions(FONTDRIVEREXT *);
void FONT_init();
}
namespace EAGL {
extern FONTDRIVER EAGLdriver;
extern FONTDRIVEREXT EAGLdriverext;
}

typedef _STL::vector<CFont::FontRef> FontRefs;
extern FontRefs fontRefs __asm__("_5CFont.fontRefs");
extern int g_bReady;
extern CScreen *g_pScreen;

void CFont::InitClass(CScreen *screen) {
    SetScreen(screen);
    FONT_installdriver(&EAGL::EAGLdriver);
    FONT_installdriverextensions(&EAGL::EAGLdriverext);
    FONT_init();
    g_bReady = 1;
    fontRefs.clear();
    fontRefs.reserve(32);
}

FONT *CFont::CreateHandle(char *name) {
    if (!g_bReady)
        return 0;
    for (FontRefs::iterator it = fontRefs.begin(); it != fontRefs.end(); ++it) {
        if (it->name == name) {
            ++it->references;
            return it->handle;
        }
    }
    FontRef entry;
    entry.name = name;
    entry.handle = (FONT *)FONT_create(name);
    entry.references = 1;
    fontRefs.push_back(entry);
    return entry.handle;
}

void CFont::DestroyHandle(FONT *font) {
    if (!g_bReady)
        return;
    for (FontRefs::iterator it = fontRefs.begin(); it != fontRefs.end(); ++it) {
        if (it->handle == font) {
            if (--it->references == 0) {
                FONT_destroy(it->handle);
                it->handle = 0;
                it->name = 0;
                fontRefs.erase(it);
            }
            return;
        }
    }
}

void CFont::ShutdownClass() {
    g_pScreen = 0;
    g_bReady = 0;
    for (FontRefs::iterator it = fontRefs.begin(); it != fontRefs.end(); ++it)
        FONT_destroy(it->handle);
    fontRefs.clear();
}

void CFont::SetScreen(CScreen *screen) {
    g_pScreen = screen;
}
