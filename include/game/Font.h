#ifndef FONT_H
#define FONT_H
// A scoped view of CFont. Method names come from the original symbols; member names follow what the code does with them.
#include "Color.h"
#include "FontLibrary.h"
#ifdef GAME_WHOLE_FILE
#include "profile.h"
#include <vector>
#endif

class CScreen;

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
