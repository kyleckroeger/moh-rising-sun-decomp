// EAGL's message output, to the handler if there is one and otherwise to standard output. See docs/research/level-setup.md.
#include <stdarg.h>
#include <stdio.h>

static int (*gPrintHandler)(const char *, va_list) = 0;

namespace EAGL {
int gPrintVerboseness = 2;

int PrintMessage(int level, const char *format, ...) {
    int result = 0;
    if (level <= gPrintVerboseness) {
        va_list args;
        // The compiler saves the register state here. See src/game/font.cpp.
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
