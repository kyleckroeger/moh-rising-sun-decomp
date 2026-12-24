// AI-assisted GR8E69 reconstruction. See docs/research/level-setup.md.
#include <stdarg.h>
#include <stdio.h>

extern "C" int (*gPrintHandler)(const char *, va_list);
namespace EAGL {
extern int gPrintVerboseness;

int PrintMessage(int level, const char *format, ...) {
    int result = 0;
    if (level <= gPrintVerboseness) {
        va_list args;
        // The compiler saves the register state here. See src/game/font_drawf.cpp.
        *args = *(__va_list_tag *)__builtin_saveregs();
        if (gPrintHandler)
            result = gPrintHandler(format, args);
        else
            result = vfprintf(stdout, format, args);
        va_end(args);
    }
    return result;
}
}
