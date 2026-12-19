// AI-assisted reconstruction from GR8E69. See docs/SceneObjects.md.
#include "WorldRequest.h"

void ReadChunkCallbackCPT(int, int status, void *data) {
    CWorldObject *world = (CWorldObject *)data;
    CWorldObject::SRequest &r = Requests(world).head.next->data;
    if (status != 1)
        return;
    int count = FILESYS_completeop(r.operation);
    r.operation = 0;
    r.cursor += count;
    r.position += count;
    world->progress += (float)count / r.cpt->size;
    if (r.cursor - (char *)r.cpt < r.cpt->size) {
        if (!r.cancelled) {
            r.operation = FILESYS_read(r.file, r.position, r.cursor, 65536, 100, world);
            r.state = 5;
            FILESYS_callbackop(r.operation, ReadChunkCallbackCPT);
        }
    } else {
        r.operation = FILESYS_close(r.file, 100, 0);
        r.file = 0;
        r.state = 6;
    }
}

static inline char *ArchiveBuffer(const CRtcFile &file) {
    if (file.dearchived && file.needsDearchive)
        return (char *)file.archive;
    return 0;
}

void ReadChunkCallbackRTC(int, int status, void *data) {
    CWorldObject *world = (CWorldObject *)data;
    CWorldObject::SRequest &r = Requests(world).head.next->data;
    if (status != 1)
        return;
    int count = FILESYS_completeop(r.operation);
    r.operation = 0;
    r.cursor += count;
    r.position += count;
    world->progress += (float)count / r.rtc.GetFileSize();
    if (r.cursor - ArchiveBuffer(r.rtc) < r.rtc.GetFileSize()) {
        if (!r.cancelled) {
            r.operation = FILESYS_read(r.file, r.position, r.cursor, 65536, 100, world);
            r.state = 10;
            FILESYS_callbackop(r.operation, ReadChunkCallbackRTC);
        }
    } else {
        r.operation = FILESYS_close(r.file, 100, 0);
        r.file = 0;
        r.state = 11;
    }
}

void ReadChunkCallbackCDB(int, int status, void *data) {
    CWorldObject *world = (CWorldObject *)data;
    CWorldObject::SRequest &r = Requests(world).head.next->data;
    if (status != 1)
        return;
    int count = FILESYS_completeop(r.operation);
    r.operation = 0;
    r.cursor += count;
    r.position += count;
    world->progress += (float)count / r.cdb->size;
    if (r.cursor - (char *)r.cdb < r.cdb->size) {
        if (!r.cancelled) {
            r.operation = FILESYS_read(r.file, r.position, r.cursor, 65536, 100, world);
            r.state = 16;
            FILESYS_callbackop(r.operation, ReadChunkCallbackCDB);
        }
    } else {
        r.operation = FILESYS_close(r.file, 100, 0);
        r.file = 0;
        r.state = 17;
    }
}
