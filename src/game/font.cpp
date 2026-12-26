// AI-assisted reconstruction from GR8E69 font.cpp. See docs/Rendering.md.
#include "FontDriver.h"
#include "Screen.h"
#include <math.h>
#include <stdarg.h>

extern "C" {
void *FONT_create(void *);
void FONT_destroy(void *);
void FONT_installdriver(FONTDRIVER *);
void FONT_installdriverextensions(FONTDRIVEREXT *);
void FONT_init();
int vsprintf(char *, const char *, va_list);
}
namespace EAGL {
extern FONTDRIVER EAGLdriver;
extern FONTDRIVEREXT EAGLdriverext;
}
extern FONT *FONTstand;

typedef _STL::vector<CFont::FontRef> FontRefs;
FontRefs CFont::fontRefs;
static CScreen *g_pScreen = 0;
static int g_bReady = 0;

// CFont's constructor and destructor.
// Stand-in: the startup function is named after a default constructor that comes first in the file, and that the linker
// removed because nothing calls it. Its body is not known.
CFont::CFont() {}

CFont::CFont(char *name) {
    handle = CreateHandle(name);
    handle->field48 = 1;
    handle->field4c = 0;
    justification = 0;
    snapY = 0;
    snapX = 0;
}

CFont::~CFont() {
    if (handle != FONTstand)
        DestroyHandle(handle);
    handle = 0;
}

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

// CFont::DrawText snaps coordinates through the screen's 2D transform when asked and applies
// the justification before drawing.
void CFont::DrawText(float x, float y, const char *text) {
    float drawX, drawY;
    if (snapX)
        drawX = floorf(x * CScreen::m_2dXScale + CScreen::m_2dXDisp + 0.5f);
    else
        drawX = x;
    if (snapY)
        drawY = floorf(y * CScreen::m_2dYScale + CScreen::m_2dYDisp + 0.5f);
    else
        drawY = y;
    if (justification)
        ComputeJustification(drawX, drawY, text);
    FONT_drawtexta(handle, drawX, drawY, (const unsigned char *)text);
}

// A fragment of the original font.cpp: formatted drawing and the justification adjustment. Names come from the symbol
// table.
void CFont::DrawTextF(float x, float y, const char *format, ...) {
    char text[1024];
    va_list args;
    *args = *(__va_list_tag *)__builtin_saveregs(); // Inferred: va_start written out, so the copy is inline.
    vsprintf(text, format, args);
    if (justification)
        ComputeJustification(x, y, text);
    DrawText(x, y, text);
}

// CFont::SetColor.
// Stand-in: the linker removed a function between DrawTextF and SetColor. Its constants are left in .rodata: the one for
// converting an unsigned int to float, then 0.5. Frontline's font.cpp has DrawTextCentered there, which starts from the
// middle of the screen; what this one did beyond that is not known.
static float RemovedFunction() { return (float)g_pScreen->width * 0.5f; }

void CFont::SetColor(CColor color) { handle->color = *(unsigned int *)&color; }

CColor CFont::GetColor() {
    unsigned int packed = handle->color;
    CColor color;
    color.r = 0;
    color.g = 0;
    color.b = 0;
    color.a = 255;
    color.r = packed >> 24;
    color.g = packed >> 16;
    color.b = packed >> 8;
    color.a = packed;
    return color;
}

// CFont's depth, scale and justification accessors and the rendered-size query.
// The depth argument is not used.
void CFont::SetDepth(unsigned int depth) { handle->depth = 0.0f; }

void CFont::GetScale(float &x, float &y) {
    x = handle->scaleX;
    y = handle->scaleY;
}

void CFont::SetScale(float x, float y) {
    handle->scaleX = x;
    handle->scaleY = y;
}

void CFont::SetJustification(unsigned int value) { justification = value; }

unsigned int CFont::GetJustification() { return justification; }

void CFont::GetRenderedSize(const char *text, float &width, float &height) {
    float left = 0.0f, top = 0.0f;
    FONT_getrecta(handle, (const unsigned char *)text, &left, &top, &width, &height);
    width += left;
    height += top;
}

// A fragment of the original font.cpp: moving a text position by its justification flags. Names come from the symbol
// table; what the flag bits mean is inferred from the code.
void CFont::ComputeJustification(float &x, float &y, const char *text) {
    float width, height;
    GetRenderedSize(text, width, height);
    if (justification & 2)
        x -= width * 0.5f;
    else if (justification & 1)
        x -= width;
    if (justification & 8)
        y -= height * 0.5f;
    else if (justification & 4)
        y -= height;
}
