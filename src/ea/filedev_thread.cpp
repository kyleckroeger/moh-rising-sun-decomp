// Adapted from kyleckroeger/moh-frontline-decomp (CC0). See docs/research/frontline-runtime.md.
#include "FileReadRequest.h"

extern "C" {
int OSReceiveMessage(void*, void**, int);
int PClseek(int, int, int);
int PCread(int, void*, int);
long DVDGetDriveStatus();
void THREAD_yield(int);
}

int StartNonAlignedAyncRead(DVDFileInfo*, void*, long, long);
void AyncDVDRead(DVDFileInfo*);
void iFILE_CommandCompleteCallback(int);

static void* ReadFileThreadFunc(void*) {
    void* message;

    for (;;) {
        HANDLE_def* handle;
        void* buffer;
        int offset;
        int size;
        long status;

        OSReceiveMessage(&ReadFileThreadMsgQ, &message, 1);
        handle = gCurRead.handle;
        buffer = gCurRead.buffer;
        offset = gCurRead.requestOffset;
        size = gCurRead.requestSize;
        if (handle->type == 3) {
            PClseek(handle->file, offset, 0);
            PCread(handle->file, buffer, size);
        } else {
            StartNonAlignedAyncRead(&handle->dvd, buffer, offset, size);
            OSReceiveMessage(&ReadFileThreadMsgQ, &message, 1);
            while (gCurRead.state != 5) {
                AyncDVDRead(&handle->dvd);
                OSReceiveMessage(&ReadFileThreadMsgQ, &message, 1);
            }
        }
        for (;;) {
            status = DVDGetDriveStatus();
            if (status == 0 || status == 8 || status == 1)
                break;
            THREAD_yield(100);
        }
        iFILE_CommandCompleteCallback(1);
    }
}
