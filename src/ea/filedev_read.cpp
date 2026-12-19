// Adapted from kyleckroeger/moh-frontline-decomp (CC0). See docs/research/frontline-runtime.md.
#include "FileReadRequest.h"

extern "C" int OSSendMessage(void*, void*, int);

int readfile(HANDLE_def* handle, void* buffer, int offset, int size) {
    gCurRead.handle = handle;
    gCurRead.buffer = buffer;
    gCurRead.requestOffset = offset;
    gCurRead.requestSize = size;
    OSSendMessage(&ReadFileThreadMsgQ, 0, 1);
    return 1;
}
