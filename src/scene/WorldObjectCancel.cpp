// AI-assisted reconstruction from GR8E69. See docs/SceneObjects.md.
#include "WorldRequest.h"

void DebugMsg(const char *, ...);

static int AtomicCancelRequest(int, void *data) {
    CWorldObject::SRequest &r = *(CWorldObject::SRequest *)data;
    if (r.operation) {
        switch (r.state) {
        case 3:
        case 8:
        case 14: {
            int status = FILESYS_opstatus(r.operation);
            if (status) {
                if (status == 1) {
                    r.file = FILESYS_completeop(r.operation);
                    r.operation = FILESYS_close(r.file, 100, 0);
                    r.file = 0;
                } else {
                    FILESYS_completeop(r.operation);
                    r.operation = 0;
                }
            } else {
                FILESYS_cancelop(r.operation);
            }
            break;
        }
        default:
            FILESYS_cancelop(r.operation);
        }
    }
    return 0;
}

void CWorldObject::CancelRequest(SRequest &r) {
    if (r.cancelled) {
        DebugMsg("Request on file has already been cancelled, ignoring this cancellation.\n");
        return;
    }
    r.cancelled = 1;
    if (r.operation)
        FILESYS_atomic(AtomicCancelRequest, 0, 0, &r);
    else if (r.file) {
        r.operation = FILESYS_close(r.file, 100, 0);
        r.file = 0;
    }
    r.state = r.operation ? 19 : 20;
}

static inline WorldCompartments::iterator FindCompartment(WorldCompartments::iterator first,
                                                         WorldCompartments::iterator last,
                                                         CCompartment *const &value) {
    WorldCompartments::iterator pos = first;
    for (; pos != last; ++pos) {
        if (*pos == value)
            break;
    }
    return pos;
}

void CWorldObject::CancelRequestImmediately(WorldRequests::iterator it) {
    if ((*it).cancelled) {
        DebugMsg("CWorldObject::CancelRequestImmediately(): Request has already been cancelled, promoting to "
                 "immediate cancellation.\n");
    } else {
        DebugMsg("CWorldObject::CancelRequestImmediately(): Cancelling a request immediately.\n");
        FILESYS_atomic(AtomicCancelRequest, 0, 0, &*it);
    }
    if ((*it).operation) {
        FILESYS_waitop((*it).operation);
        FILESYS_completeop((*it).operation);
        (*it).operation = 0;
    }
    if ((*it).file)
        FILESYS_closesync((*it).file, 100);
    if ((*it).block) {
        if ((*it).compartment) {
            WorldCompartments &list = Compartments(this);
            WorldCompartments::iterator pos = FindCompartment(list.begin(), list.end(), (*it).compartment);
            if (pos != list.end())
                list.erase(pos);
            g_cmpFactory.Release((*it).compartment);
        }
        blockPool.Give((*it).block);
    }
    Requests(this).erase(it);
}
