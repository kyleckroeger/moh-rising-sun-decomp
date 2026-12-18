// AI-assisted reconstruction from GR8E69.
#include "RealCopy.h"

extern "C" void MEM_copy(void *dest, const void *source, int length) {
    CopyForward(dest, source, length);
}
