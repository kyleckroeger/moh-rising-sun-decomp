// AI-assisted reconstruction from GR8E69.
#include "RealCopy.h"

extern "C" void SNDI_memcpy(void *dest, const void *source, int length) {
    CopyForward(dest, source, length);
}
