// AI-assisted GR8E69 reconstruction. See docs/research/level-setup.md.
#ifdef DECOMP_COMPARE
#include <stdarg.h>
#include <stdio.h>

extern "C" int (*gPrintHandler)(const char *, va_list);
namespace EAGL {
extern int gPrintVerboseness;

int PrintMessage(int level, const char *format, ...) {
    int result = 0;
    if (level <= gPrintVerboseness) {
        va_list args;
        va_start(args, format);
        if (gPrintHandler)
            result = gPrintHandler(format, args);
        else
            result = vfprintf(stdout, format, args);
        va_end(args);
    }
    return result;
}
}
#endif
