// AI-assisted reconstruction from GR8E69. See docs/SceneObjects.md.
#include "WorldRequest.h"
#include "WorldVolume.h"

void DebugMsg(const char *, ...);
void NullDeallocateArchiveBuffer(void *);

static inline CCompartment *AllocateCompartment(CompartmentFactory &factory) {
    if (factory.used < factory.capacity) {
        void **block = factory.freeList;
        void **next = (void **)*block;
        CCompartment *value = (CCompartment *)block;
        if (value)
            value = new (value) CCompartment;
        factory.freeList = next;
        factory.used++;
        return value;
    }
    return 0;
}

static inline void AlignCursor(char *&cursor, unsigned int alignment) {
    cursor = (char *)(((unsigned int)cursor + alignment - 1) & ~(alignment - 1));
}

static inline bool Available(const CWorldObject::BlockPool &pool) {
    return pool.used < pool.capacity;
}

void CWorldObject::ServiceDataStreamer(float) {
    int wait, queued;
    // Group the initial queue read with flag initialization to preserve load order.
    do {
        queued = Requests(this).count;
        wait = 0;
    } while (false);
    if (!queued)
        return;
    do {
        SRequest &r = Requests(this).head.next->data;
        switch (r.state) {
        // Acquire a block or arrange to recycle a compartment marked for release.
        case 0: {
            if (Available(blockPool)) {
                r.block = blockPool.Take();
                r.cursor = (char *)r.block;
                r.state = 1;
                wait = 0;
                break;
            }
            CCompartment *old = 0;
            WorldCompartments::iterator it(0);
            for (it = ((WorldCompartments *)compartmentListHeader)->begin();
                 it != Compartments(this).end(); ++it) {
                old = *it;
                if (old->releasePending)
                    break;
            }
            if (it != Compartments(this).end()) {
                r.compartment = old;
                r.block = (void **)old->name;
                r.reuseBlock = 1;
                old->drawEnabled = 0;
                CCDBObject *collision = (CCDBObject *)old->GetLocalBoundingVolume((ISceneNode::EVolumeType)0);
                if (collision)
                    ((CWorldVolume *)worldVolumeStorage)->RemoveSubVolume(*collision);
                CCDBObject *detail = (CCDBObject *)old->GetLocalBoundingVolume((ISceneNode::EVolumeType)5);
                if (detail)
                    ((CWorldVolume *)worldVolumeStorage)->RemoveSubVolume(*detail);
                r.cursor = (char *)r.block;
                r.state = 1;
                wait = 1;
            } else {
                DebugMsg("** Waiting for a compartment slot! **");
                r.state = 0;
                wait = 1;
            }
            break;
        }
        case 1:
            if (r.reuseBlock) {
                WorldCompartments::iterator pos =
                    FindCompartment(Compartments(this).begin(), Compartments(this).end(), r.compartment);
                Compartments(this).erase(pos);
                g_cmpFactory.Release(r.compartment);
                r.compartment = 0;
            }
            r.state = 2;
            break;
        // Load the CPT, saving the end of its data before loading the optional RTC.
        case 2: {
            char path[128];
            AlignCursor(r.cursor, 128);
            r.state = 3;
            r.cpt = (WorldChunkHeader *)r.cursor;
            r.position = 0;
            GetCptFilename(r.index, path, sizeof(path));
            r.operation = FILESYS_open(path, 33, 100, 0);
            break;
        }
        case 3:
            if (FILESYS_opstatus(r.operation) == 1) {
                r.file = FILESYS_completeop(r.operation);
                r.state = 4;
                r.operation = 0;
            } else
                wait = 1;
            break;
        case 4:
            r.operation = FILESYS_read(r.file, r.position, r.cursor, 65536, 100, this);
            r.state = 5;
            FILESYS_callbackop(r.operation, ReadChunkCallbackCPT);
            wait = 1;
            break;
        case 5:
        case 10:
        case 16:
            wait = 1;
            break;
        case 6:
            if (FILESYS_opstatus(r.operation) == 1) {
                FILESYS_completeop(r.operation);
                r.afterCpt = r.cursor;
                r.operation = 0;
                r.state = 7;
            } else
                wait = 1;
            break;
        // The RTC can use a separate archive buffer.
        case 7: {
            char path[128];
            r.state = 8;
            GetRtcFilename(r.index, path, sizeof(path));
            r.operation = FILESYS_open(path, 33, 100, 0);
            break;
        }
        case 8:
            if (FILESYS_opstatus(r.operation) == 1) {
                r.file = FILESYS_completeop(r.operation);
                r.state = 9;
                r.operation = 0;
                if (r.file) {
                    do {
                        if (!archiveBuffer)
                            break;
                        r.rtc.SetArchiveBuffer(archiveBuffer, NullDeallocateArchiveBuffer);
                        r.cursor = ArchiveBuffer(r.rtc);
                        goto archiveReady;
                    } while (false);
                    r.rtc.SetArchiveBuffer(r.cursor, NullDeallocateArchiveBuffer);
                archiveReady:
                    r.position = 0;
                } else {
                    r.file = 0;
                    r.state = 12;
                }
            } else
                wait = 1;
            break;
        case 9:
            r.operation = FILESYS_read(r.file, r.position, r.cursor, 65536, 100, this);
            r.state = 10;
            FILESYS_callbackop(r.operation, ReadChunkCallbackRTC);
            wait = 1;
            break;
        case 11:
            if (FILESYS_opstatus(r.operation) == 1) {
                FILESYS_completeop(r.operation);
                r.operation = 0;
                r.rtc.Dearchive();
                r.state = 12;
            } else
                wait = 1;
            break;
        // Assemble the compartment, then load its collision data after the CPT.
        case 12:
            r.compartment = AllocateCompartment(g_cmpFactory);
            r.compartment->Init(r.index, (char *)r.block, (CPTHeader *)r.cpt, 0, &r.rtc);
            r.cursor = r.afterCpt;
            r.state = 13;
            break;
        case 13: {
            char path[128];
            AlignCursor(r.cursor, 16);
            r.state = 14;
            r.cdb = (WorldChunkHeader *)r.cursor;
            r.position = 0;
            GetCdbFilename(r.index, path, sizeof(path));
            r.operation = FILESYS_open(path, 33, 100, 0);
            break;
        }
        case 14:
            if (FILESYS_opstatus(r.operation) == 1) {
                r.file = FILESYS_completeop(r.operation);
                r.state = 15;
                r.operation = 0;
            } else
                wait = 1;
            break;
        case 15:
            r.operation = FILESYS_read(r.file, r.position, r.cursor, 65536, 100, this);
            r.state = 16;
            FILESYS_callbackop(r.operation, ReadChunkCallbackCDB);
            wait = 1;
            break;
        case 17:
            if (FILESYS_opstatus(r.operation) == 1) {
                FILESYS_completeop(r.operation);
                r.operation = 0;
                r.state = 18;
            } else
                wait = 1;
            break;
        case 18: {
            r.compartment->InitCDB(r.index, (char *)r.block, (CDB *)r.cdb);
            Compartments(this).push_back(r.compartment);
            CCDBObject *collision = (CCDBObject *)r.compartment->GetLocalBoundingVolume((ISceneNode::EVolumeType)0);
            ((CWorldVolume *)worldVolumeStorage)->AddSubVolume(*collision);
            CCDBObject *detail = (CCDBObject *)r.compartment->GetLocalBoundingVolume((ISceneNode::EVolumeType)5);
            if (detail)
                ((CWorldVolume *)worldVolumeStorage)->AddSubVolume(*detail);
            Requests(this).pop_front();
            wait = 1;
            break;
        }
        // Drain pending I/O before returning a cancelled request to the pool.
        case 19:
            if (FILESYS_opstatus(r.operation)) {
                FILESYS_completeop(r.operation);
                r.operation = 0;
                if (r.file) {
                    r.operation = FILESYS_close(r.file, 100, 0);
                    r.file = 0;
                    wait = 1;
                } else
                    r.state = 20;
            } else
                wait = 1;
            break;
        case 20:
            if (r.block) {
                if (r.compartment) {
                    WorldCompartments &list = Compartments(this);
                    WorldCompartments::iterator pos = FindCompartment(list.begin(), list.end(), r.compartment);
                    if (pos != list.end())
                        list.erase(pos);
                    g_cmpFactory.Release(r.compartment);
                }
                blockPool.Give(r.block);
            }
            Requests(this).pop_front();
            wait = 1;
            break;
        }
    } while (!wait && Requests(this).count);
}
