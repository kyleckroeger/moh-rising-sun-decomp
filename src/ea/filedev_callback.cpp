// Adapted from kyleckroeger/moh-frontline-decomp (CC0). See docs/research/frontline-runtime.md.
#include "FileReadRequest.h"

extern "C" int OSSendMessage(void*, void*, int);

static void AyncDVDCallback(long, DVDFileInfo*) {
    OSSendMessage(&ReadFileThreadMsgQ, (void*)1, 1);
}
