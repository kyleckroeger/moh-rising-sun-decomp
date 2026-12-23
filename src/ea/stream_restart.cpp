// Adapted from kyleckroeger/moh-frontline-decomp (CC0). See docs/research/frontline-runtime.md.
#include "EAStreamView.h"

extern "C" {
void MEM_copy(void*, const void*, int);
int FILESYS_read(int, int, void*, int, int, void*);
void FILESYS_callbackop(int, void (*)(int, int, void*));
}

int inbetween(char*, char*, char*);
void freerequest(STREAMHEADERtag*, REQUESTSTRUCTtag*);
void readcallback(int, int, void*);

static void restartstream(STREAMHEADERtag* header, int priority) {
    unsigned char* read;
    unsigned char* marker;
    int space;
    int length;
    REQUESTSTRUCTtag* request;

    while (header->read != header->requestStart) {
        marker = header->read;
        int id = STREAM_GET32(marker);

        if (id == -1)
            header->read = header->chunkStart;
        else if (id == -2)
            header->read += STREAM_GET32(header->read + 4);
        else
            break;
    }
    MUTEX_lock(header->mutex);
    for (;;) {
        REQUESTSTRUCTtag* first = header->first;
        REQUESTSTRUCTtag* next = first->next;
        if (!next || next->state == 1)
            break;
        if (inbetween((char*)header->read, (char*)header->write, (char*)next->start - 1))
            break;
        freerequest(header, first);
    }
    MUTEX_unlock(header->mutex);
    if (header->read > header->write) {
        space = header->read - header->write - 33;
    } else {
        space = header->bufferEnd - header->write - 32;
        if (space < header->minimum) {
            length = header->write - header->requestStart;
            if (header->current->type == 1) {
                if (header->read - header->chunkStart < length + 1) {
                    header->state = 2;
                    return;
                }
            } else if (header->read - header->chunkStart - 32 < length + 1) {
                header->state = 2;
                return;
            }
            // For disc requests, align the write cursor after copying the pending bytes.
            if (length % 32 == 0 || header->current->type == 1)
                header->chunkStart = header->bufferStart;
            else
                header->chunkStart = header->bufferStart - (length % 32 - 32);
            MEM_copy(header->chunkStart, header->requestStart, length);
            marker = header->requestStart;
            put32(marker, -1);
            put32(marker + 4, 8);
            marker = header->chunkStart;
            header->requestStart = marker;
            header->write = marker + length;
            read = header->read;
            if (STREAM_GET32(read) == -1) {
                header->read = marker;
                space = header->bufferEnd - header->write - 32;
            } else {
                space = read - header->write - 1;
            }
        }
    }
    if (space < header->minimum) {
        header->state = 2;
        return;
    }
    request = header->current;
    if (request->type == 1) {
        if (header->position + space > request->size)
            header->requested = request->size - header->position;
        else
            header->requested = space;
        MEM_copy(header->write, request->source, header->requested);
        request->source += header->requested;
        readcallback(0, 0, header);
    } else {
        header->requested = header->minimum;
        header->fileOp = FILESYS_read(header->handle, header->position, header->write, header->requested, priority, header);
        if (header->fileOp)
            FILESYS_callbackop(header->fileOp, readcallback);
    }
}
