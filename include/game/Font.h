#ifndef FONT_H
#define FONT_H
// A scoped view of CFont and of the FONT record it holds. Method names come from the
// original symbols; member names follow what the code does with them.
#include "Color.h"
#ifdef GAME_WHOLE_FILE
#include "profile.h"
#include <vector>
#endif

struct FONT {
    unsigned char unknown00[10];
    unsigned short count;
    unsigned int flags;
    unsigned char unknown10[2];
    unsigned char descent;
    unsigned char ascent;
    int table;
    unsigned char unknown18[4];
    int shapeOffset;
    unsigned int color;
    unsigned char unknown24[4];
    float depth;
    unsigned char unknown2c[12];
    float scaleX;
    float scaleY;
    unsigned char unknown40[8];
    int field48;
    int field4c;
};

class CScreen;

// The FONT library's text entry points; floats pass in registers.
extern "C" void FONT_getrecta(FONT *font, const unsigned char *text, float *x, float *y, float *w, float *h);
extern "C" void FONT_drawtexta(FONT *font, float x, float y, const unsigned char *text);
extern "C" void FONT_getrectw(FONT *font, const unsigned short *text, float *x, float *y, float *w, float *h);
extern "C" void FONT_drawtextw(FONT *font, float x, float y, const unsigned short *text);

class CFont {
public:
    struct FontRef {
        FONT *handle;
        char *name;
        int references;
    };
#ifdef GAME_WHOLE_FILE
    static _STL::vector<FontRef> fontRefs;
#endif
    static void InitClass(CScreen *);
    static void ShutdownClass();
    CFont();
    CFont(char *name);
    ~CFont();
    static FONT *CreateHandle(char *name);
    static void DestroyHandle(FONT *font);
    static void SetScreen(CScreen *screen);
    void SetColor(CColor color);
    CColor GetColor();
    void SetDepth(unsigned int depth);
    void GetScale(float &x, float &y);
    void SetScale(float x, float y);
    void SetJustification(unsigned int value);
    unsigned int GetJustification();
    void DrawText(float x, float y, const char *text);
    void DrawTextF(float x, float y, const char *format, ...);
    void GetRenderedSize(const char *text, float &width, float &height);
    void ComputeJustification(float &x, float &y, const char *text);

    FONT *handle;
    int field04;
    int snapY;
    int snapX;
    unsigned int justification;
};
#endif
