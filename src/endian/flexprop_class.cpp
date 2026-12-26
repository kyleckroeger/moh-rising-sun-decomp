// AI-assisted reconstruction from GR8E69. See docs/BPD.md. flexprop.cpp emits this instance; it stays apart because that file's
// other weak copies load a string, which the checker of weak copies doesn't accept.
#include "Endian.h"

class FlexPropClassFormat;

template void ChangeEndian<FlexPropClassFormat *>(FlexPropClassFormat *&);
