// AI-assisted reconstruction from GR8E69 world_object.cpp, with Medal of Honor: Frontline (CC0-1.0, by kyleckroeger and
// contributors) as a semantic reference. See docs/SceneObjects.md.
#include "profile.h"
#include <map>
#include "DwiContainers.h"
#include "GameObjects.h"
#include "CRC.h"
#include "PartitionNodes.h"
#include "WorldObject.h"
#include "Bullet.h"
#include "BulletReflection.h"
#include "Compartment.h"
#include "DecalManager.h"
#include "FileSystem.h"
#include "GameSettings.h"
#include "ParticleClock.h"
#include "SoundControls.h"

struct BSObject;
class TriggerObject;
int BSSendMessage(unsigned short, BSObject *, TriggerObject *, BSObject *, void *);
void DebugMsg(const char *, ...);
int TLT_IsCompartmentReady();
void TLT_InitCompartment();
int GetVisualSizeFromIndex(int);
int GetCollisionSizeFromIndex(int);
int GetRTCSizeFromIndex(int);
void GetCompartmentCPTNameFromIndex(int, char *, int);
void GetCompartmentCDBNameFromIndex(int, char *, int);
void GetCompartmentRTCNameFromIndex(int, char *, int);
void MakeNoise(void *, CAIObject *, const CVector3 &, int, float, bool, int);

void GetCptFilenameFromBigFile(int index, char *name, int size) { GetCompartmentCPTNameFromIndex(index, name, size); }
void GetCdbFilenameFromBigFile(int index, char *name, int size) { GetCompartmentCDBNameFromIndex(index, name, size); }
void GetRtcFilenameFromBigFile(int index, char *name, int size) { GetCompartmentRTCNameFromIndex(index, name, size); }

void (*CWorldObject::GetCptFilename)(int, char *, int) = GetCptFilenameFromBigFile;
void (*CWorldObject::GetCdbFilename)(int, char *, int) = GetCdbFilenameFromBigFile;
void (*CWorldObject::GetRtcFilename)(int, char *, int) = GetRtcFilenameFromBigFile;
int CWorldObject::m_sCompartmentSize = 0;

// The compartments themselves: four slots and a list of the free ones, chained through their first word.
struct CompartmentFactory {
    // Runs on zeroed storage, so nothing is freed.
    CompartmentFactory(int count, CCompartment *buffer) {
        if (owned)
            DWI_free(storage);
        storage = buffer ? buffer : (CCompartment *)dwi::AllocateMemory(sizeof(CCompartment) * count);
        freeList = 0;
        capacity = count;
        owned = !buffer;
        used = 0;
        int i = count;
        while (i > 0) {
            --i;
            *(void ***)(storage + i) = freeList;
            freeList = (void **)(storage + i);
        }
    }
    CCompartment *Allocate() {
        if (used < capacity) {
            void **block = freeList;
            void **next = (void **)*block;
            CCompartment *value = new (block) CCompartment;
            freeList = next;
            used++;
            return value;
        }
        return 0;
    }
    void Release(CCompartment *compartment) {
        used--;
        compartment->~CCompartment();
        void **block = (void **)compartment;
        *block = freeList;
        freeList = block;
    }
    CCompartment *storage;
    void **freeList;
    int capacity;
    int used;
    int owned;
};
static CCompartment g_cmpStorage[4];
static CompartmentFactory g_cmpFactory(4, g_cmpStorage);

static inline CWorldObject::CompartmentList::iterator FindCompartment(CWorldObject::CompartmentList::iterator first,
                                                                     CWorldObject::CompartmentList::iterator last,
                                                                     CCompartment *const &value) {
    CWorldObject::CompartmentList::iterator pos = first;
    for (; pos != last; ++pos) {
        if (*pos == value)
            break;
    }
    return pos;
}

static inline char *ArchiveBuffer(const CRtcFile &file) {
    if (file.dearchived && file.needsDearchive)
        return (char *)file.archive;
    return 0;
}

// The caller lends the archive buffer and keeps its ownership.
static void NullDeallocateArchiveBuffer(void *) {}

inline void CWorldObject::BlockPool::Init(int blockSize, int count, void *buffer) {
    storage = buffer ? (char *)buffer : (char *)dwi::AllocateMemory(blockSize * count);
    freeList = 0;
    size = blockSize;
    capacity = count;
    used = 0;
    owned = !buffer;
    while (count > 0) {
        --count;
        *(void **)(storage + size * count) = freeList;
        freeList = (void **)(storage + size * count);
    }
}

CWorldObject::CWorldObject()
    : volume(8), drawEnabled(1), field_134(0), sharedLoaded(0) {
    void ***slot = borrowedBlocks;
    for (int i = 0; i < 4; ++i) *slot++ = 0;
    compartments.reserve(4);
    requests.reserve(5);
    if (!TLT_IsCompartmentReady()) TLT_InitCompartment();

    int count = 0;
    int runtimeSize = 0;
    int loadSize = 0;
    int archiveSize = 0;
    int visual;
    for (int index = 0; (visual = GetVisualSizeFromIndex(index)) >= 0; ++index) {
        int collision = GetCollisionSizeFromIndex(index);
        int rtc = GetRTCSizeFromIndex(index);
        if (rtc > archiveSize) archiveSize = rtc;
        int extra = collision;
        if (rtc > collision) extra = rtc;
        int load = visual + extra;
        if (load > loadSize) loadSize = load;
        load = visual + collision;
        if (load > runtimeSize) runtimeSize = load;
        ++count;
    }
    if (count > 4) count = 4;
    if (count * (loadSize - runtimeSize) > archiveSize) {
        m_sCompartmentSize = runtimeSize;
        archiveBuffer = (char *)DWI_alloc("source/object/world_object.cpp:386", archiveSize, 1024);
    } else {
        m_sCompartmentSize = loadSize;
        archiveBuffer = 0;
    }
    bool special = false;
    if (g_GameSettings.profile->saveData.mission == 1) special = g_GameSettings.profile->saveData.level == 16;
    if (!special && m_sCompartmentSize < 1210000)
        m_sCompartmentSize = 1210000;
    m_sCompartmentSize += 144;
    blockPool.Init(m_sCompartmentSize, count);
}

CWorldObject::~CWorldObject() {
    ReleaseAll();
    if (archiveBuffer) DWI_free(archiveBuffer);
}

void *CWorldObject::Borrow(int &size) {
    if (size == -1)
        size = m_sCompartmentSize * 4;
    if (size > m_sCompartmentSize * 4) {
        size = 0;
        return 0;
    }
    void **lowest = 0;
    int count = (size - 1) / m_sCompartmentSize + 1;
    for (int i = 0; i < count; i++) {
        void **block = blockPool.Take();
        if (!lowest || (int)lowest > (int)block)
            lowest = block;
        borrowedBlocks[i] = block;
    }
    return lowest;
}

void CWorldObject::Return() {
    for (int i = 0; i < 4; i++) {
        void **block = borrowedBlocks[i];
        if (block) {
            blockPool.Give(block);
            borrowedBlocks[i] = 0;
        }
    }
}

static inline void SendCompartmentEvent(const unsigned short &event, int index) {
    BSSendMessage(event, 0, 0, 0, (void *)index);
}

void CWorldObject::Acquire(const SAcquireSet &set, bool reset, bool notify) {
    if (!sharedLoaded) {
        sharedLoaded = 1;
        CCompartment::LoadShared();
    }
    if (reset) {
        progress = 0.0f;
        compartmentCount = 0;
    }
    for (unsigned int i = 0; i < 4; i++)
        g_GameSettings.SetCurrentCompartmentID(i, set.compartments[i]);

    RequestList::iterator it;
    for (it = requests.begin(); it != requests.end();) {
        RequestList::iterator old = it++;
        if ((*old).cancelled)
            continue;
        bool missing = true;
        for (int j = 0; j < 4 && missing; j++)
            missing = (*old).index != set.compartments[j];
        if (missing) {
            if (requests.size() < requests.max_size())
                CancelRequest(*old);
            else
                CancelRequestImmediately(old);
        }
    }
    for (CompartmentList::iterator current = compartments.begin();
         current != compartments.end(); ++current) {
        CCompartment *compartment = *current;
        if (requests.size() && requests.front().compartment == compartment)
            continue;
        int index = compartment->index;
        bool missing = true;
        for (int j = 0; j < 4 && missing; j++)
            missing = compartment->index != set.compartments[j];
        compartment->releasePending = missing;
        if (compartment->releasePending != 0)
            SendCompartmentEvent(51, index);
    }
    for (int i = 0; i < 4; i++) {
        int index = set.compartments[i];
        bool pending = false;
        if (!GetCompartment(index)) {
            for (it = requests.begin(); it != requests.end(); ++it) {
                if ((*it).index == index && !(*it).cancelled) {
                    pending = true;
                    break;
                }
            }
            if (!pending)
                StartLoadingCompartment(index);
        }
        if (!pending || notify)
            SendCompartmentEvent(50, index);
    }
}

void CWorldObject::ReleaseAll() {
    for (RequestList::iterator it = requests.begin(); it != requests.end();) {
        RequestList::iterator old = it++;
        CancelRequestImmediately(old);
    }
    requests.clear();
    for (CompartmentList::iterator it = compartments.begin(); it != compartments.end(); ++it) {
        CCompartment *compartment = *it;
        CCDBObject *collision = (CCDBObject *)compartment->GetLocalBoundingVolume((ISceneNode::EVolumeType)0);
        if (collision)
            volume.RemoveSubVolume(*collision);
        CCDBObject *detail = (CCDBObject *)compartment->GetLocalBoundingVolume((ISceneNode::EVolumeType)5);
        if (detail)
            volume.RemoveSubVolume(*detail);
        // Init takes the block as its name pointer. Return it after destruction.
        void **block = (void **)compartment->name;
        g_cmpFactory.Release(compartment);
        blockPool.Give(block);
    }
    compartments.clear();
}

CCompartment *CWorldObject::GetCompartment(int index) {
    for (CompartmentList::iterator it = compartments.begin(); it != compartments.end(); ++it) {
        if ((*it)->index == index)
            return *it;
    }
    return 0;
}

void CWorldObject::HandleExplosion(const CExplosion &explosion) {
    for (CompartmentList::iterator it = compartments.begin(); it != compartments.end(); ++it)
        (*it)->HandleExplosion(explosion);
}

void CWorldObject::StartLoadingCompartment(int index) {
    if (requests.size() == requests.max_size()) {
        for (RequestList::iterator it = requests.begin(); it != requests.end(); ++it) {
            if ((*it).cancelled) {
                CancelRequestImmediately(it);
                break;
            }
        }
    }
    SRequest r;
    r.index = index;
    r.state = 0;
    r.file = 0;
    r.operation = 0;
    r.reuseBlock = 0;
    r.cancelled = 0;
    r.block = 0;
    r.cursor = 0;
    r.afterCpt = 0;
    r.position = 0;
    r.cpt = 0;
    r.cdb = 0;
    r.compartment = 0;
    requests.push_back(r);
    compartmentCount++;
}

void ReadChunkCallbackCPT(int, int status, void *data) {
    CWorldObject *world = (CWorldObject *)data;
    CWorldObject::SRequest &r = world->requests.front();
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

void ReadChunkCallbackRTC(int, int status, void *data) {
    CWorldObject *world = (CWorldObject *)data;
    CWorldObject::SRequest &r = world->requests.front();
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
    CWorldObject::SRequest &r = world->requests.front();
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
        queued = requests.size();
        wait = 0;
    } while (false);
    if (!queued)
        return;
    do {
        SRequest &r = requests.front();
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
            CompartmentList::iterator it(0);
            for (it = compartments.begin(); it != compartments.end(); ++it) {
                if ((old = *it)->releasePending != 0)
                    break;
            }
            if (it != compartments.end()) {
                r.compartment = old;
                r.block = (void **)old->name;
                r.reuseBlock = 1;
                old->drawEnabled = 0;
                CCDBObject *collision = (CCDBObject *)old->GetLocalBoundingVolume((ISceneNode::EVolumeType)0);
                if (collision)
                    volume.RemoveSubVolume(*collision);
                CCDBObject *detail = (CCDBObject *)old->GetLocalBoundingVolume((ISceneNode::EVolumeType)5);
                if (detail)
                    volume.RemoveSubVolume(*detail);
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
                CompartmentList::iterator pos =
                    FindCompartment(compartments.begin(), compartments.end(), r.compartment);
                compartments.erase(pos);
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
            r.compartment = g_cmpFactory.Allocate();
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
            compartments.push_back(r.compartment);
            CCDBObject *collision = (CCDBObject *)r.compartment->GetLocalBoundingVolume((ISceneNode::EVolumeType)0);
            volume.AddSubVolume(*collision);
            CCDBObject *detail = (CCDBObject *)r.compartment->GetLocalBoundingVolume((ISceneNode::EVolumeType)5);
            if (detail)
                volume.AddSubVolume(*detail);
            requests.pop_front();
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
                    CompartmentList &list = compartments;
                    CompartmentList::iterator pos = FindCompartment(list.begin(), list.end(), r.compartment);
                    if (pos != list.end())
                        list.erase(pos);
                    g_cmpFactory.Release(r.compartment);
                }
                blockPool.Give(r.block);
            }
            requests.pop_front();
            wait = 1;
            break;
        }
    } while (!wait && requests.size());
}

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

void CWorldObject::CancelRequestImmediately(RequestList::iterator it) {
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
            CompartmentList &list = compartments;
            CompartmentList::iterator pos = FindCompartment(list.begin(), list.end(), (*it).compartment);
            if (pos != list.end())
                list.erase(pos);
            g_cmpFactory.Release((*it).compartment);
        }
        blockPool.Give((*it).block);
    }
    requests.erase(it);
}

static inline float ImpactDot(const CVector3 &a, const CVector3 &b) {
    float d = a.x * b.x + a.y * b.y;
    d += a.z * b.z;
    return d;
}

void CWorldObject::HandleBulletCollision(CBullet *bullet, const CCollision &collision) {
    const float threshold = 0.0001f;
    const SClsnContact *contact = collision.contacts;
    int hit = 1;
    const CDBTri *triangle = (const CDBTri *)contact->feature;
    if (triangle->flags != -1) {
        for (CompartmentList::iterator it = compartments.begin(); it != compartments.end(); ++it) {
            CCompartment *part = *it;
            if (contact->subVolume == (int)part->GetLocalBoundingVolume((ISceneNode::EVolumeType)5)) {
                hit = part->DoTextureSwap(triangle->flags);
                break;
            }
        }
    }
    if (hit) {
        CMatrix effect;
        effect.Ident();
        CVector3 right, front, axis(1.0f, 0.0f, 0.0f), direction, reflected;
        bullet->GetForward(direction);
        float dot = Dot(contact->normal, direction);
        float scale = dot * -2.0f;
        reflected.x = contact->normal.x * scale;
        reflected.y = contact->normal.y * scale;
        reflected.z = contact->normal.z * scale;
        reflected += direction;
        Normalize(reflected);
        bool back = true;
        if (!(dot > threshold))
            back = false;
        float alignment = __builtin_fabsf(ImpactDot(reflected, axis));
        if (!(alignment > 0.9999f)) {
            SetCross(front, reflected, axis);
            Normalize(front);
            SetCross(right, front, reflected);
        } else {
            CVector3 zAxis(0.0f, 0.0f, 1.0f);
            SetCross(right, reflected, zAxis);
            Normalize(right);
            SetCross(front, reflected, right);
        }
        CMatrix &result = effect;
        result.SetRight(right);
        result.SetFront(front);
        result.SetUp(reflected);
        result.SetPos(contact->position);
        bool alternate = triangle->flags >= 0;
        int projectile = bullet->AsProjectile() != 0;
        bool through = CSurfaceType::IsShootThru(triangle->surface, alternate);
        if (projectile || through) {
            unsigned int crc = CSurfaceType::GetParticleCRC(triangle->surface, alternate);
            if (crc) {
                IMovingSceneNode *system = (IMovingSceneNode *)CPSManager::Create(crc, true, (eParticleSystem)0);
                if (system)
                    system->SetTMLocalToWorld(result);
            }
        }
        if (projectile)
            CDecalManager::AddBulletDecal(collision, back);
        int sound = CSurfaceType::GetSoundIndex(triangle->surface, alternate);
        if (sound) {
            PlayBackgroundImpactSound(bullet, sound);
            MakeNoise(0, bullet->GetFiredBy() ? bullet->GetFiredBy()->GetAIObject() : 0, contact->position, 4, 0.6f, false, 2);
        }
        if (through)
            bullet->Penetrate(collision);
    } else {
        bullet->Penetrate(collision);
    }
}

static inline void Advance(CCompartment *const &object, float dt) {
    object->BeginUpdate(dt);
}

void CWorldObject::BeginUpdate(float delta) {
    if (requests.size())
        ServiceDataStreamer(delta);
    Advance(CCompartment::GetShared(), delta);
    for (CompartmentList::iterator i = compartments.begin(); i != compartments.end(); ++i)
        Advance(*i, delta);
    CVector3 low, high;
    volume.CWorldVolume::GetExtents(low, high);
    extentMinX->value = low.x;
    extentMinY->value = low.y;
    extentMaxX->value = high.x;
    extentMaxY->value = high.y;
}

void CWorldObject::Draw(CDrawContext &context) {
    CCompartment::GetShared()->Draw(context);
    for (CompartmentList::iterator it = compartments.begin(); it != compartments.end(); ++it) {
        CCompartment *compartment = *it;
        if (compartment->IsDrawEnabled() && compartment->IsVisible(context))
            compartment->Draw(context);
    }
}

void CWorldObject::DrawShadows(CDrawContext &context) {
    for (CompartmentList::iterator it = compartments.begin(); it != compartments.end(); ++it) {
        CCompartment *compartment = *it;
        if (compartment->IsDrawEnabled() && compartment->IsVisible(context))
            compartment->DrawShadows(context);
    }
}

IVolume *CWorldObject::GetLocalBoundingVolume(ISceneNode::EVolumeType) const { return (IVolume *)&volume; }
IVolume *CWorldObject::GetWorldBoundingVolume(ISceneNode::EVolumeType) const { return (IVolume *)&volume; }
int CWorldObject::IsVisible(CDrawContext &) const { return 1; }
unsigned int CWorldObject::IsDrawEnabled() const { return drawEnabled; }
EClsnId CWorldObject::GetCollisionId() const { return (EClsnId)0; }
