// Adapted from kyleckroeger/moh-frontline-decomp (CC0). See docs/research/frontline-runtime.md.
#include "FileReadRequest.h"

READREQUEST gCurRead;

extern "C" int DVDReadAsyncPrio(DVDFileInfo*, void*, long, long, void (*)(long, DVDFileInfo*), long);
void AyncDVDCallback(long, DVDFileInfo*);
void QEndOp();

static int StartNonAlignedAyncRead(DVDFileInfo* info, void* buffer, long offset, long size) {
    if (size == 0) {
        QEndOp();
        return 0;
    }
    gCurRead.size = size;
    gCurRead.offset = offset;
    gCurRead.dest = (int)buffer;
    gCurRead.destAlignedDown = gCurRead.dest & ~31;
    gCurRead.destAlignedUp = (gCurRead.dest + 31) & ~31;
    gCurRead.destEnd = gCurRead.dest + gCurRead.size;
    gCurRead.destEndAligned = gCurRead.destEnd & ~31;
    gCurRead.offsetAligned = gCurRead.offset & ~31;
    gCurRead.offsetAlignedUp = (gCurRead.offset + 31) & ~31;
    gCurRead.offsetEnd = gCurRead.offset + gCurRead.size;
    gCurRead.offsetEndAligned = gCurRead.offsetEnd & ~31;
    gCurRead.queued = 0;
    gCurRead.misalign = offset - gCurRead.offsetAligned;
    gCurRead.headLength = 32 - gCurRead.misalign;
    if (size < 32) {
        gCurRead.state = 1;
        gCurRead.queued = DVDReadAsyncPrio(info, gCurRead.temp, (gCurRead.offsetEnd - gCurRead.offsetAligned + 31) & ~31,
                                           gCurRead.offsetAligned, AyncDVDCallback, 2);
    } else if (gCurRead.misalign != 0) {
        gCurRead.state = 2;
        gCurRead.queued += DVDReadAsyncPrio(info, gCurRead.temp, (gCurRead.headLength + 31) & ~31,
                                            gCurRead.offsetAligned, AyncDVDCallback, 2);
    } else if (gCurRead.dest == gCurRead.destAlignedUp && gCurRead.dest < gCurRead.destEndAligned) {
        gCurRead.state = 3;
        gCurRead.queued = DVDReadAsyncPrio(info, (void*)gCurRead.dest, gCurRead.destEndAligned - gCurRead.dest,
                                           gCurRead.offset, AyncDVDCallback, 2);
    } else if (gCurRead.destEnd > gCurRead.dest) {
        int length = (gCurRead.destEnd - gCurRead.dest + 31) & ~31;
        if (length > 16384)
            length = 16384;
        gCurRead.state = 4;
        gCurRead.queued += DVDReadAsyncPrio(info, gCurRead.temp, length, gCurRead.offset, AyncDVDCallback, 2);
    }
    return gCurRead.size;
}
