// AI-assisted reconstruction from GR8E69. See docs/Rendering.md.
#include "EAGLFont.h"
#include <dolphin/gx/GXTransform.h>

using namespace EAGL;

void EAGLFont::draw(FONT *font, const FONTCHAR *glyph, float x, float y) {
    FONTCHARBUF entry;
    entry.glyph = (FONTCHAR *)glyph;
    entry.x = x;
    entry.y = y;
    drawarray(font, &entry, 1);
}

void EAGLFont::destroyfont(FONT *font) {
    FontDrawData *data = DrawData(font);
    if (data->states) {
        MEM_free(data->states);
        data->states = 0;
    }
}

void EAGLFont::enddraw(FONT *) {
    if (!viewport->privateData.unknown_194) {
        if (!projection)
            GXSetProjection(viewport->privateData.projectionMatrix, GX_PERSPECTIVE);
        else
            GXSetProjection(viewport->privateData.projectionMatrix, GX_ORTHOGRAPHIC);
    }
    GeoPrimStateExtension::gStateInitialized = false;
    savestate.Use();
}
