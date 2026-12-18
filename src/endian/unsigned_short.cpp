// AI-assisted reconstruction from GR8E69. See docs/BPD.md.
#include "change_endian_impl.h"

void ChangeEndian(unsigned short &value) {
    SwapObjectBytes(value);
}
