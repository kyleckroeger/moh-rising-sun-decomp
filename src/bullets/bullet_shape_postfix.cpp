// AI-assisted GR8E69 reconstruction. See docs/research/animation-render-tails.md.
#include <string.h>

extern char kPeriod asm("kPeriod.6648");

static void _ConvertShapeNamePostfixForPlatform(char *name) {
    char *extension = strrchr(name, kPeriod);
    if (extension)
        strncpy(extension, ".gsh", 4);
}
