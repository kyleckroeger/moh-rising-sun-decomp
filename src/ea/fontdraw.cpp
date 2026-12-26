// AI-assisted reconstruction from GR8E69. See docs/Loading.md.
#include "FontDriver.h"

extern "C" {
void* FONT_bsearch(int, char*, int, int);
int FONT_getkern(FONT*, FONTCHAR*, int);
}

// The other case of an ASCII or Latin-1 letter, or zero.
static int FONT_switchcase(int ch) {
    if (ch >= 'A' && ch <= 'Z')
        return ch + 32;
    if (ch >= 'a' && ch <= 'z')
        return ch - 32;
    if (ch >= 0xc0 && ch <= 0xd6)
        return ch + 32;
    if (ch >= 0xd8 && ch <= 0xde)
        return ch + 32;
    if (ch >= 0xe0 && ch <= 0xf6)
        return ch - 32;
    if (ch >= 0xf8 && ch <= 0xfe)
        return ch - 32;
    return 0;
}

/* inferred: a glyph by character code, from its slot when the table is
   indexed by code - 32, otherwise by binary search */
static inline FONTCHAR* FONT_findchar(FONT* font, int ch) {
    int stride = 12;
    char* table = (char*)font + font->table;
    if (font->flags & 0x40000)
        stride = 16;

    if (ch - 32 < font->count) {
        FONTCHAR* glyph = (FONTCHAR*)(table + (ch - 32) * stride);
        if (glyph->code == ch)
            return glyph;
    }
    return (FONTCHAR*)FONT_bsearch(ch, table, font->count, stride);
}

template <class T> void FONT_drawtextx(FONT* font, float x, float y, const T* text, void* user) {
    FONTCHARBUF batch[128];
    float scaleX;
    float scaleY;
    float startX;
    int count = 0;
    int first = 1;
    int prev = 0;
    startX = x;
    if (FONTcurrentdriver->begin)
        FONTcurrentdriver->begin(font);
    scaleX = font->scaleX;
    scaleY = font->scaleY;
    while (*text) {
        int ch = *text;
        FONTCHAR* glyph = FONT_findchar(font, ch);
        if (!glyph) {
            if (*text == '\n') {
                x = startX;
                prev = 0;
                text++;
                y += (int)((font->ascent + font->descent) * scaleY);
                continue;
            }
            ch = FONT_switchcase(ch);
            if (ch)
                glyph = FONT_findchar(font, ch);
            if (!glyph) {
                ch = 127;
                glyph = FONT_findchar(font, ch);
            }
            if (!glyph) {
                text++;
                continue;
            }
        }
        int kern = FONT_getkern(font, glyph, prev);
        x += kern * scaleX;
        if (FONTcurrentdriverext.drawbatch) {
            batch[count].glyph = glyph;
            batch[count].x = x;
            batch[count].y = y;
            count++;
            if (count == 128) {
                if (user) {
                    FONTcurrentdriverext.drawbatchuser(font, batch, count, user, first);
                    first = 0;
                } else {
                    FONTcurrentdriverext.drawbatch(font, batch, count);
                }
                count = 0;
            }
        } else {
            FONTcurrentdriver->draw(font, glyph, x, y);
        }
        if (font->flags & 0x40000)
            x += glyph->wideAdvance * scaleX;
        else
            x += glyph->advance * scaleX;
        prev = ch;
        text++;
    }
    if (count) {
        if (user)
            FONTcurrentdriverext.drawbatchuser(font, batch, count, user, first);
        else
            FONTcurrentdriverext.drawbatch(font, batch, count);
    }
    if (FONTcurrentdriver->end)
        FONTcurrentdriver->end(font);
}

template <class T> void FONT_getrectx(FONT* font, const T* text, float* x, float* y, float* w, float* h) {
    float scaleX = font->scaleX;
    float scaleY = font->scaleY;
    float penX = 0.0f;
    float penY = 0.0f;
    float minX = 1.0e7f;
    float maxX = -1.0e7f;
    float minY = 1.0e7f;
    float maxY = -1.0e7f;
    int prev = 0;
    while (*text) {
        int ch = *text;
        FONTCHAR* glyph = FONT_findchar(font, ch);
        if (!glyph) {
            if (*text == '\n') {
                penX = 0.0f;
                prev = 0;
                text++;
                penY += (int)((font->ascent + font->descent) * scaleY);
                continue;
            }
            ch = FONT_switchcase(ch);
            if (ch)
                glyph = FONT_findchar(font, ch);
            if (!glyph) {
                ch = 127;
                glyph = FONT_findchar(font, ch);
            }
            if (!glyph) {
                text++;
                continue;
            }
        }
        int kern = FONT_getkern(font, glyph, prev);
        penX += kern * scaleX;
        float left = penX + glyph->xoffset * scaleX;
        float top = penY + glyph->yoffset * scaleY;
        if (!(left >= minX))
            minX = left;
        if (!(top >= minY))
            minY = top;
        float right = left + glyph->width * scaleX;
        float bottom = top + glyph->height * scaleY;
        if (!(right <= maxX))
            maxX = right;
        if (!(bottom <= maxY))
            maxY = bottom;
        if (font->flags & 0x40000)
            penX += glyph->wideAdvance * scaleX;
        else
            penX += glyph->advance * scaleX;
        prev = ch;
        text++;
    }
    if (x)
        *x = !(maxX <= minX) ? minX : 0.0f;
    if (y)
        *y = !(maxY <= minY) ? minY : 0.0f;
    if (w)
        *w = !(maxX <= minX) ? maxX - minX : 0.0f;
    if (h)
        *h = !(maxY <= minY) ? maxY - minY : 0.0f;
}

extern "C" {
void FONT_drawtexta(FONT* font, float x, float y, const unsigned char* text) {
    FONT_drawtextx<unsigned char>(font, x, y, text, 0);
}

void FONT_drawtextw(FONT* font, float x, float y, const unsigned short* text) {
    FONT_drawtextx<unsigned short>(font, x, y, text, 0);
}

void FONT_getrecta(FONT* font, const unsigned char* text, float* x, float* y, float* w, float* h) {
    FONT_getrectx<unsigned char>(font, text, x, y, w, h);
}

void FONT_getrectw(FONT* font, const unsigned short* text, float* x, float* y, float* w, float* h) {
    FONT_getrectx<unsigned short>(font, text, x, y, w, h);
}
}
