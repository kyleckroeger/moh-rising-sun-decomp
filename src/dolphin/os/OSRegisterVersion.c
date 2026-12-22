// AI-assisted adaptation of dolsdk2004 OS.c. See docs/Dolphin.md.
#include <dolphin/os.h>

void OSRegisterVersion(const char* id) {
    OSReport("%s\n", id);
}
