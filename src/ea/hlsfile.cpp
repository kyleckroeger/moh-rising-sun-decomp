// High-level file services: existence, size and whole-file loads, and BIG archive headers, each run as an atomic
// FILESYS operation. Allocation goes through gFileSysOpts. The request record
// and gFileSysOpts members are inferred from offsets and are not original.
#include "EACore.h"

struct FILEREQUEST {
    const char* name;
    int field4;
    int size;
    int sync;
    int memflags;
};

extern FILESYSOPTS gFileSysOpts;

extern "C" {
int BIG_typeofheader(void*);
int BIG_sizeofheader(void*);
}

static int sync_priority = 100;

extern "C" bool FILE_exists(const char* name) {
    return FILESYS_existssync(name, sync_priority);
}

static int filesizeatom(int priority, void* data) {
    FILEREQUEST* request = (FILEREQUEST*)data;
    int handle;

    if (FILESYS_opensync(request->name, 1, priority, &handle)) {
        int size = FILESYS_sizesync(handle, priority - 1);

        FILESYS_closesync(handle, priority - 1);
        return size;
    }
    return 0;
}

extern "C" int FILE_size(const char* name) {
    FILEREQUEST request;

    request.name = name;
    request.sync = 1;
    return FILESYS_atomic(filesizeatom, 0, sync_priority, &request);
}

extern "C" int FILE_sizez(const char* name) {
    FILEREQUEST request;

    request.name = name;
    request.sync = 0;
    return FILESYS_atomic(filesizeatom, 0, sync_priority, &request);
}

static int loadfileatom(int priority, void* data) {
    FILEREQUEST* request;
    int handle;
    void* buffer;
    int size;

    request = (FILEREQUEST*)data;

    if (FILESYS_opensync(request->name, 1, priority, &handle)) {
        size = FILESYS_sizesync(handle, priority - 1);
        buffer = gFileSysOpts.malloc(request->name, size, request->memflags);

        if (buffer) {
            FILESYS_readsync(handle, 0, buffer, size, priority - 1);
            FILESYS_closesync(handle, priority - 1);
            return (int)buffer;
        }
        FILESYS_closesync(handle, priority - 1);
        return 0;
    }
    return 0;
}

extern "C" void* FILE_loadz(const char* name, int memflags) {
    FILEREQUEST request;

    request.name = name;
    request.memflags = memflags;
    request.sync = 0;
    return (void*)FILESYS_atomic(loadfileatom, 0, sync_priority, &request);
}

static int loadbigheaderatom(int priority, void* data) {
    FILEREQUEST* request = (FILEREQUEST*)data;
    int handle;

    if (FILESYS_opensync(request->name, 1, priority, &handle)) {
        char* header = (char*)gFileSysOpts.malloc(request->name, 2704, request->size);

        if (header) {
            int size;

            FILESYS_readsync(handle, 0, header, 2704, priority - 1);
            if (BIG_typeofheader(header) == 0) {
                gFileSysOpts.mfree(header);
                FILESYS_closesync(handle, priority - 1);
                return 0;
            }
            size = BIG_sizeofheader(header);
            if (size > 2704) {
                char* full = (char*)gFileSysOpts.malloc(request->name, size, request->size);

                if (full) {
                    MEM_copy(full, header, 2704);
                    gFileSysOpts.mfree(header);
                    header = full;
                    FILESYS_readsync(handle, 2704, full + 2704, size - 2704, priority - 1);
                } else {
                    gFileSysOpts.mfree(header);
                    FILESYS_closesync(handle, priority - 1);
                    return 0;
                }
            }
            FILESYS_closesync(handle, priority - 1);
            return (int)header;
        }
        FILESYS_closesync(handle, priority - 1);
        return 0;
    }
    return 0;
}

extern "C" void* FILE_loadbigheader(const char* name, int memflags) {
    FILEREQUEST request;

    request.name = name;
    request.size = memflags;
    request.sync = 1;
    return (void*)FILESYS_atomic(loadbigheaderatom, 0, sync_priority, &request);
}
