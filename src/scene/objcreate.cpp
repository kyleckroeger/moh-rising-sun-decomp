// AI-assisted reconstruction from GR8E69, with Medal of Honor: Frontline as a semantic reference; see
// docs/SceneObjects.md. Original source file: objcreate.cpp. Function, class and global names come from the symbols; local
// and member names are descriptive.
#include "profile.h"
#include <map>
#include "DwiContainers.h"
#include "EAGLGCBuffer.h"
#include "EAGLDrawObject.h"
#include "MorphNames.h"
#include "Sphere.h"
#include "VolFrustum.h"
#include "SoldierHands.h"
#include "CRC.h"
#include "SceneObjects.h"
#include "AIDoodad.h"
#include "AnimatedVolume.h"
#include "AnimObjectFactory.h"
#include "Box.h"
#include "BoxSetters.h"
#include "CollisionVolume.h"
#include "GameSettings.h"
#include "IDestructible.h"
#include "MPWeaponSet.h"
#include "ObjCreate.h"
#include "ParticleClock.h"
#include "PlayerObject.h"
#include "Projector.h"
#include "ScriptEvents.h"
#include "ScriptPool.h"
#include "ScriptRuntime.h"
#include "ScriptSystem.h"
#include "ScriptTimers.h"
#include "StaticMesh.h"
#include "StaticObjectFactory.h"
#include "StringCRC.h"
#include "Thrown.h"
#include "Toilet.h"
#include "TriggerObject.h"
#include <string.h>

extern "C" void *DWI_alloc(const char *, int, int);
void DebugMsg(const char *, ...);
int BSSendMessage(unsigned short, BSObject *, TriggerObject *, BSObject *, void *);
void ForceUpdateProximityTriggerStatus(BSGO_Basic *, bool);
void *CreateBots(TriggerObject *);
void BotSetup();
extern int g_bInMultiplayerMode;

void AddObjectToDestroyList(BSGO_Basic *);
void DestroySingleQueueElement();
void ProcessCreationQueue();
void NonVisDestructFarthestSoldiers(int);
BSGO_Soldier *CreateGerman(TriggerObject *, int, int, bool, bool *);
void QueueCreateGerman(TriggerObject *, int, int);
void *CreateMechanic(TriggerObject *, int, int, void *);
void *CreateBasicAnimatedMech(TriggerObject *, int, int);
void *CreateEnvModMechanic(TriggerObject *, int);
void *CreateEnemy(TriggerObject *, int, int);
void *CreatePowerup(TriggerObject *, int, int);
void *CreateCollisionVolume(TriggerObject *, int);
void *CreatePlayer(TriggerObject *, int);
void *CreateDestructable(TriggerObject *, int, int);
CVolBox *AllocateBoxVolume();
void FreeBoxVolume(void *);
CVolSphere *AllocateSphereVolume();
void FreeSphereVolume(void *);

static inline float Length(const CVector3 &v) {
    float sum = v.x * v.x + v.y * v.y;
    sum += v.z * v.z;
    return sqrtf(sum);
}
static inline void Normalize(CVector3 &v) {
    float length = Length(v);
    if (length != 0.0f) {
        float scale = 1.0f / length;
        v.x *= scale;
        v.y *= scale;
        v.z *= scale;
    }
}

// The player part of the saved game data. The count and the players stand in one structure: CreatePlayer takes its address
// before it asks for the player's index. The name is descriptive.
struct PlayerSetup {
    unsigned char playerCount;
    unsigned char unknown_1[3];
    SMPPlayerSlot players[4];
};
// The name is descriptive. That this was an inline function shows in its callers, which compute the addresses of the
// three results before they need them.
static inline void GetAngles(TriggerObject *trigger, float &x, float &y, float &z) {
    CMatrix matrix;
    trigger->GetMatrix(matrix);
    matrix.ToEulerXYZ(x, y, z);
}

// Queue entries; the two struct names and their members are descriptive.
struct DelayDestroyEntry {
    BSGO_Basic *object; // +0x00
    int frame;          // +0x04; g_frameCounter when queued
};
struct GermanCreationEntry {
    TriggerObject *trigger; // +0x00
    int index;              // +0x04
    int value08;            // +0x08
    int wait;               // +0x0c; frames spent in the queue
};

CDumpObjectContainer::CDumpObjectContainer() {
    first = last = 0;
    count = 0;
    capacity = 0;
}

CDumpObjectContainer::~CDumpObjectContainer() {
    delete[] objects;
    objects = 0;
}

void CDumpObjectContainer::Reset() {
    if (!objects) {
        LevelFileContentsStruct_ *resource = TLT_FindNextResourceByType((TLTResourceID)27, 0);
        capacity = resource->data[58]->value;
        if (!capacity)
            capacity = 25;
        objects = (DumpObject *)DWI_alloc("source/ai_script/objcreate.cpp:190", capacity * sizeof(DumpObject), 1024);
    }
    memset(objects, 0, capacity * sizeof(DumpObject));
    first = last = 0;
    count = 0;
}

void CDumpObjectContainer::AddDumpObject(CStaticObject *object, const PickupInfo &pickup, bool keep) {
    DumpObject *dump = AllocateDumpObject();
    dump->object = object;
    dump->pickup = pickup;
    dump->keep = keep;
    dump->next = 0;
    dump->previous = last;
    if (last)
        last->next = dump;
    last = dump;
    if (!first)
        first = dump;
    count++;
}

void CDumpObjectContainer::DeleteDumpObject(DumpObject *dump) {
    dump->object = 0;
    if (first == dump) {
        first = dump->next;
        if (last == dump)
            last = 0;
        else
            first->previous = 0;
    } else if (last == dump) {
        last = dump->previous;
        last->next = 0;
    } else {
        dump->next->previous = dump->previous;
        dump->previous->next = dump->next;
    }
    FreeDumpObject(dump);
    count--;
}

DumpObject *CDumpObjectContainer::GetDumpObject(CStaticObject *object) {
    DumpObject *dump = first;
    while (dump->object != object) {
        dump = dump->next;
        if (!dump)
            return 0;
    }
    return dump;
}

DumpObject *CDumpObjectContainer::AllocateDumpObject() {
    DumpObject *dump = GetAvailableObject();
    if (!dump)
        dump = DeleteOldest(true);
    return dump;
}

void CDumpObjectContainer::FreeDumpObject(DumpObject *dump) { dump->inUse = 0; }

DumpObject *CDumpObjectContainer::GetAvailableObject() {
    DumpObject *dump = objects;
    int i;
    for (i = 0; i < capacity; i++, dump++) {
        if (!dump->inUse)
            break;
    }
    if (i == capacity)
        dump = 0;
    if (dump)
        dump->inUse = 1;
    return dump;
}

DumpObject *CDumpObjectContainer::DeleteOldest(bool reuse) {
    DumpObject *dump;
    for (dump = first; dump; dump = dump->next) {
        if (!dump->keep)
            break;
    }
    if (dump) {
        if (dump->pickup.script)
            BSObjectTriggerEvent(dump->pickup.script, 43, 0, 0, true);
        MarkDumpObjectForDestruction(dump);
        if (reuse) {
            dump->inUse = 1;
            return dump;
        }
    }
    return 0;
}

DumpObject *CDumpObjectContainer::GetFirstDumpObject() { return first; }

DumpObject *CDumpObjectContainer::GetNextDumpObject(DumpObject *dump) { return dump->next; }

static BSUtilObjectInstanceMemoryAllocator g_pObjectAllocators[2]; // [0] for the destructable objects, [1] for the rest.
static BSUtilObjectInstanceMemoryAllocator g_pVolumeAllocator;
static BSUtilObjectInstanceMemoryAllocator g_pAnimatedVolumeAllocator;
static BSUtilObjectInstanceMemoryAllocator g_pEnvModMechAllocator;
CDumpObjectContainer g_DumpObjectContainer;
BSGO_Player g_BSGOPlayer;
static GermanCreationEntry g_pGermanCreationQueue[15];
static DelayDestroyEntry g_pDelayDestroyList[10];
static int g_delayDestroyHead;
static int g_delayDestroyTail;
static unsigned int g_frameCounter;
BSGO_Basic *g_pBoxList;
BSGO_Basic *g_pGermanList;
BSGO_Basic *g_pTankList;
BSGO_Basic *g_pAnimatedMechList;
int g_numActiveSoldiers;
int g_maxActiveSoldiers;
static float g_fDumpObjectCollisionRadius;
int g_iNumberOfEnemiesSpawned;
int g_iGermanCreationQueueHeadIndex = 0;
int g_iGermanCreationQueueTailIndex = 0;
static int g_iNumGermansQueuedThisFrame = 0;

int CreateObjectGetMemoryRequirements() {
    int size = g_pObjectAllocators[0].ComputeNeededSize(72, 200, 0);
    size += g_pObjectAllocators[1].ComputeNeededSize(268, 25, 0);
    size += (16 - (size & 15)) & 15;
    size += g_pVolumeAllocator.ComputeNeededSize(80, 450, 16);
    size += (16 - (size & 15)) & 15;
    size += g_pEnvModMechAllocator.ComputeNeededSize(144, 50, 16);
    size += (16 - (size & 15)) & 15;
    return size + g_pAnimatedVolumeAllocator.ComputeNeededSize(64, 50, 16);
}

void InitObjectCreators() {
    int size = CreateObjectGetMemoryRequirements();
    char *memory = (char *)BSUtilGetMemory(size, 16);
    g_pObjectAllocators[0].Init(memory, 72, 200, 0);
    memory += g_pObjectAllocators[0].ComputeNeededSize(72, 200, 0);
    g_pObjectAllocators[1].Init(memory, 268, 25, 0);
    memory += g_pObjectAllocators[1].ComputeNeededSize(268, 25, 0);
    memory += (16 - ((int)memory & 15)) & 15;
    g_pVolumeAllocator.Init(memory, 80, 450, 16);
    memory += g_pVolumeAllocator.ComputeNeededSize(80, 450, 16);
    memory += (16 - ((int)memory & 15)) & 15;
    g_pEnvModMechAllocator.Init(memory, 144, 50, 16);
    memory += g_pEnvModMechAllocator.ComputeNeededSize(144, 50, 16);
    memory += (16 - ((int)memory & 15)) & 15;
    g_pAnimatedVolumeAllocator.Init(memory, 64, 50, 16);
    g_pAnimatedVolumeAllocator.ComputeNeededSize(64, 50, 16);
    g_pBoxList = 0;
    g_pGermanList = 0;
    g_pTankList = 0;
    g_pAnimatedMechList = 0;
    g_frameCounter = 3;
    g_delayDestroyHead = 0;
    g_delayDestroyTail = 0;
    for (int i = 0; i < 10; i++)
        {
        g_pDelayDestroyList[i].frame = 0;
        g_pDelayDestroyList[i].object = 0;
    }
    g_numActiveSoldiers = 0;
    LevelFileContentsStruct_ *resource = TLT_FindNextResourceByType((TLTResourceID)27, 0);
    g_maxActiveSoldiers = resource->data[46]->value;
    g_iNumGermansQueuedThisFrame = 0;
    g_iGermanCreationQueueHeadIndex = 0;
    g_iGermanCreationQueueTailIndex = 0;
    for (int j = 0; j < 15; j++) {
        g_pGermanCreationQueue[j].trigger = 0;
        g_pGermanCreationQueue[j].index = -1;
        g_pGermanCreationQueue[j].value08 = 0;
        g_pGermanCreationQueue[j].wait = 0;
    }
    resource = TLT_FindNextResourceByType((TLTResourceID)25, 0);
    g_fDumpObjectCollisionRadius = *(float *)&resource->data[36]->value;
    g_DumpObjectContainer.Reset();
    g_iNumberOfEnemiesSpawned = 0;
}

void ShutdownObjectCreators() {
    while (g_delayDestroyHead != g_delayDestroyTail)
        DestroySingleQueueElement();
    CDumpObjectContainer *container = &g_DumpObjectContainer;
    container->~CDumpObjectContainer();
    new (container) CDumpObjectContainer;
    g_pBoxList = 0;
    g_pGermanList = 0;
    g_pTankList = 0;
    g_pAnimatedMechList = 0;
}

void UpdateObjectCreation() {
    while (g_delayDestroyHead != g_delayDestroyTail &&
           g_frameCounter - g_pDelayDestroyList[g_delayDestroyHead].frame > 1)
        DestroySingleQueueElement();
    int waited = 0;
    for (int i = g_iGermanCreationQueueHeadIndex; i != g_iGermanCreationQueueTailIndex;) {
        if (++g_pGermanCreationQueue[i].wait > 6)
            waited++;
        i++;
        i = i > 14 ? 0 : i;
    }
    NonVisDestructFarthestSoldiers(g_iNumGermansQueuedThisFrame + waited);
    g_iNumGermansQueuedThisFrame = 0;
    ProcessCreationQueue();
    g_frameCounter++;
}

void ProcessCreationQueue() {
    while (g_iGermanCreationQueueHeadIndex != g_iGermanCreationQueueTailIndex) {
        bool created = false;
        BSGO_Soldier *german = CreateGerman(g_pGermanCreationQueue[g_iGermanCreationQueueHeadIndex].trigger,
                                             g_pGermanCreationQueue[g_iGermanCreationQueueHeadIndex].index,
                                             g_pGermanCreationQueue[g_iGermanCreationQueueHeadIndex].value08, false, &created);
        if (!german)
            break;
        BSObjectTriggerEvent(g_pGermanCreationQueue[g_iGermanCreationQueueHeadIndex].trigger->scriptObject, 232,
                             german->script, 0, false);
        g_pGermanCreationQueue[g_iGermanCreationQueueHeadIndex].trigger = 0;
        g_pGermanCreationQueue[g_iGermanCreationQueueHeadIndex].index = -1;
        g_pGermanCreationQueue[g_iGermanCreationQueueHeadIndex].value08 = 0;
        g_pGermanCreationQueue[g_iGermanCreationQueueHeadIndex].wait = 0;
        g_iGermanCreationQueueHeadIndex++;
        g_iGermanCreationQueueHeadIndex = g_iGermanCreationQueueHeadIndex > 14 ? 0 : g_iGermanCreationQueueHeadIndex;
    }
}

int *CreateObject(TriggerObject *trigger, int index, int type, int value, void *data) {
    int *object = 0;
    switch (type) {
    case 0:
        break;
    case 1:
        object = (int *)CreateMechanic(trigger, index, value, data);
        break;
    case 11:
        object = (int *)CreateBasicAnimatedMech(trigger, index, value);
        break;
    case 2:
        object = (int *)CreateEnvModMechanic(trigger, index);
        break;
    case 3:
        object = (int *)CreateEnemy(trigger, index, value);
        break;
    case 4:
        object = (int *)CreatePowerup(trigger, index, value);
        break;
    case 7:
        object = (int *)CPSManager::Create(trigger, value, true, (eParticleSystem)1);
        break;
    case 8:
        object = (int *)CPSManager::Create(trigger, value, true, (eParticleSystem)2);
        break;
    case 10:
        object = (int *)CProjector::Create(value, true);
        break;
    case 9:
        object = (int *)CPSManager::Create(trigger, value, true, (eParticleSystem)3);
        break;
    }
    return object;
}

void *CreateEnemy(TriggerObject *trigger, int index, int value) {
    void *enemy;
    if (strcmp(trigger->GetChildScript(), "BOT3") == 0)
        enemy = CreateBots(trigger);
    else
        enemy = CreateGerman(trigger, index, value, true, 0);
    BotSetup();
    return enemy;
}

int CreateDumpObject(const CMatrix &matrix, int crc, bool keep, BSObject *script, int team, EPowerupType type) {
    PickupInfo pickup;
    CStaticObject *object = CStaticObjectFactory::AllocateStaticObject(crc, -1, &pickup);
    if (!object) {
        DebugMsg("\nERROR: Unable to create DumpObject type 0x%x.\n", crc);
        DebugMsg("The static object pool is all used up\n\n");
        return 0;
    }
    if (!g_bInMultiplayerMode) {
        object->SetTMLocalToWorld(matrix);
    } else {
        CMatrix raised(matrix);
        raised.Translate(CVector3(0.0f, 0.0f, 0.2f));
        object->SetTMLocalToWorld(raised);
    }
    CStaticMesh *mesh = object->model;
    object->Init();
    CVolSphere *local = AllocateSphereVolume();
    CVector3 center;
    mesh->GetCenter(center);
    if (!g_bInMultiplayerMode) {
        center.z += g_fDumpObjectCollisionRadius * 0.5f;
        local->center = center;
        local->SetRadius(g_fDumpObjectCollisionRadius);
    } else {
        local->center = center;
        local->SetRadius(2.0f * g_fDumpObjectCollisionRadius);
    }
    CVolSphere *world = AllocateSphereVolume();
    world->radius = local->radius;
    world->center = local->center;
    object->SetLocalBoundingVolume((ISceneNode::EVolumeType)3, local);
    object->SetLocalBoundingVolume((ISceneNode::EVolumeType)0, local);
    object->SetWorldBoundingVolume((ISceneNode::EVolumeType)3, world);
    object->SetWorldBoundingVolume((ISceneNode::EVolumeType)0, world);
    g_scene.Add(*object, 0);
    object->SetCollisionId((EClsnId)14);
    if (team > 0)
        pickup.value00 = team;
    pickup.script = script;
    if (type)
        pickup.value20 = type;
    g_DumpObjectContainer.AddDumpObject(object, pickup, keep);
    object->flags.dumpObject = 1;
    BSGO_Dummy dummy;
    dummy.proximityData[1] = 0;
    dummy.proximityData[0] = 0;
    dummy.proximityData[3] = 0;
    dummy.proximityData[2] = 0;
    dummy.script = 0;
    dummy.sceneNode.Assign((ISceneNode *)object);
    ForceUpdateProximityTriggerStatus(&dummy, true);
    return (int)object;
}

DumpObject *HitDumpObject(CStaticObject *object, PickupInfo *pickup) {
    DumpObject *dump = g_DumpObjectContainer.GetDumpObject(object);
    if (!dump) {
        pickup->value00 = 0;
        pickup->value04 = 0;
        pickup->value14 = 0;
        pickup->value20 = 0;
        pickup->value08 = 0;
        pickup->value0c = 0;
        pickup->script = 0;
        return 0;
    }
    *pickup = dump->pickup;
    return dump;
}

void MarkDumpObjectForDestruction(DumpObject *dump) {
    ((ISubject *)dump->object)->MarkForDestruction(0);
    g_DumpObjectContainer.DeleteDumpObject(dump);
}

void MarkDumpObjectForDestruction(CStaticObject *object) {
    DumpObject *dump = g_DumpObjectContainer.GetDumpObject(object);
    if (dump)
        MarkDumpObjectForDestruction(dump);
}

void DestroyDumpObject(CStaticObject *object) {
    ISceneNode *node = (ISceneNode *)object;
    if (node->GetLocalBoundingVolume((ISceneNode::EVolumeType)3))
        FreeSphereVolume((void *)node->GetLocalBoundingVolume((ISceneNode::EVolumeType)3));
    if (node->GetWorldBoundingVolume((ISceneNode::EVolumeType)3))
        FreeSphereVolume((void *)node->GetWorldBoundingVolume((ISceneNode::EVolumeType)3));
    CStaticObjectFactory::DeallocateStaticObject(object);
}

void DestroyOldestDumpObject() {
    if (g_DumpObjectContainer.count > 0)
        g_DumpObjectContainer.DeleteOldest(false);
}

void *CreateEnvModMechanic(TriggerObject *trigger, int index) { return CreateCollisionVolume(trigger, index); }

void *CreateMechanic(TriggerObject *trigger, int index, int type, void *data) {
    void *object;
    if (type == (int)0xfd092133 || type == 0x271bd574)
        object = CreatePlayer(trigger, (int)data);
    else
        object = CreateDestructable(trigger, index, type);
    return object;
}

void QueueCreateGerman(TriggerObject *trigger, int index, int value) {
    static int guysLostCount = 0;
    g_pGermanCreationQueue[g_iGermanCreationQueueTailIndex].trigger = trigger;
    g_pGermanCreationQueue[g_iGermanCreationQueueTailIndex].index = index;
    g_pGermanCreationQueue[g_iGermanCreationQueueTailIndex].value08 = value;
    g_pGermanCreationQueue[g_iGermanCreationQueueTailIndex].wait = 0;
    g_iNumGermansQueuedThisFrame++;
    g_iGermanCreationQueueTailIndex++;
    g_iGermanCreationQueueTailIndex = g_iGermanCreationQueueTailIndex > 14 ? 0 : g_iGermanCreationQueueTailIndex;
    if (g_iGermanCreationQueueTailIndex == g_iGermanCreationQueueHeadIndex) {
        guysLostCount++;
        g_iNumberOfEnemiesSpawned--;
        g_iGermanCreationQueueTailIndex--;
        g_iGermanCreationQueueTailIndex = g_iGermanCreationQueueTailIndex < 0 ? 14 : g_iGermanCreationQueueTailIndex;
        g_pGermanCreationQueue[g_iGermanCreationQueueTailIndex].trigger = 0;
        g_pGermanCreationQueue[g_iGermanCreationQueueTailIndex].index = -1;
        g_pGermanCreationQueue[g_iGermanCreationQueueTailIndex].value08 = 0;
        g_pGermanCreationQueue[g_iGermanCreationQueueTailIndex].wait = 0;
    } else {
        guysLostCount = 0;
    }
}

static inline float ZOf(const CVector3 &v) { return v.z; }

BSGO_Soldier *CreateGerman(TriggerObject *trigger, int value, int animation, bool queue, bool *) {
    if (g_numActiveSoldiers >= g_maxActiveSoldiers) {
        if (queue)
            QueueCreateGerman(trigger, value, animation);
        return 0;
    }
    g_numActiveSoldiers++;
    BSGO_Soldier *go = new BSGO_Soldier;
    AddObjectToList(go, &g_pGermanList);
    CAnimObject *anim = g_AnimObjFactory.AllocateObject(animation, SoldierClass);
    CSoldierObject *soldier = (CSoldierObject *)anim;
    CAnimObject *self = anim;
    int collision;
    switch (trigger->GetInt("Team")) {
    case 1:
        collision = 5;
        break;
    case 2:
        collision = 2;
        g_iNumberOfEnemiesSpawned++;
        break;
    case 0:
        collision = 7;
        break;
    default:
        collision = -1;
        DebugMsg("Unknown team affiliation\n");
    }
    self->SetCollisionId((EClsnId)collision);
    if (trigger->GetCRC("WeaponSlot1") == 0)
        soldier->AddWeapon(0, 0x5760e46d, 999);
    else
        soldier->AddWeapon(0, trigger->GetCRC("WeaponSlot1"), 999);
    soldier->AddWeapon(1, trigger->GetCRC("WeaponSlot2"), 999);
    soldier->AddWeapon(2, trigger->GetCRC("WeaponSlot3"), 999);
    soldier->AddWeapon(2, trigger->GetCRC("GrenadeSlot"), 999);
    if (trigger->GetCRC("Prop"))
        soldier->AttachObject(trigger->GetCRC("Prop"), "JO_prop", 0);
    CVector3 position;
    float angleX, angleY, angleZ;
    trigger->GetPosition(position);
    self->Reset();
    self->SetPosition(position);
    GetAngles(trigger, angleX, angleY, angleZ);
    self->Yaw(angleZ);
    g_scene.Add(*anim, 0);
    go->target.Assign((ISubject *)anim);
    go->proximityData[1] = 0;
    go->proximityData[0] = 0;
    go->proximityData[3] = 0;
    go->proximityData[2] = 0;
    go->scriptData.hitPoints = trigger->GetInt("HitPoints");
    go->scriptData.value40 = 0;
    go->scriptData.value44 = 0;
    go->scriptData.value48 = 0;
    go->scriptData.value4c = 0;
    go->scriptData.value50 = 2;
    go->scriptData.value3c = 1;
    if (trigger->GetChildScript()) {
        CreateBSObject(trigger->GetChildScript(), &go->script, go, trigger, &go->scriptData.scriptState);
        self->SetScript(go->script);
        BSObjectTriggerEvent(go->script, 41, (void *)value, 0, false);
    } else {
        DebugMsg("SOON TO BE ERROR! Soldier at x: %d  y: %d  z: %d  has no child script.  Thats bad\n", (int)position.x, (int)position.y, (int)ZOf(position));
#define REPEAT DebugMsg("(repeated for importance)! Soldier at x: %d  y: %d  z: %d  has no child script.  Thats bad\n", (int)position.x, (int)position.y, (int)ZOf(position));
        REPEAT REPEAT REPEAT REPEAT REPEAT REPEAT REPEAT REPEAT REPEAT
#undef REPEAT
    }
    CAISoldierDoodad *doodad = &soldier->aiDoodad;
    soldier->InitAI();
    soldier->SetCurrentWeapon(0, 0, false);
    position.Set(0.0f, 0.0f, 1.0f);
    doodad->soldier->SetUpperTranslation(position);
    doodad->soldier->SetUpperXAngleDifference(-1.2217306f, 1.5707965f);
    doodad->soldier->SetUpperZAngleDifference(-0.3490659f, 0.3490659f);
    ForceUpdateProximityTriggerStatus(go, false);
    return go;
}

void *CreateBasicAnimatedMech(TriggerObject *trigger, int value, int animation) {
    BSGO_Anim *go = new BSGO_Anim;
    go->proximityData[1] = 0;
    go->proximityData[0] = 0;
    go->proximityData[3] = 0;
    go->proximityData[2] = 0;
    go->script = 0;
    go->target.Assign(0);
    AddObjectToList(go, &g_pAnimatedMechList);
    CAnimObject *anim = g_AnimObjFactory.AllocateObject(animation, AnimClass);
    CAnimObject *self = anim;
    CVector3 position;
    float angleX, angleY, angleZ;
    trigger->GetPosition(position);
    self->Reset();
    self->SetPosition(position);
    GetAngles(trigger, angleX, angleY, angleZ);
    self->Yaw(angleZ);
    g_scene.Add(*anim, 0);
    go->target.Assign((ISubject *)anim);
    if (trigger->GetChildScript()) {
        CreateBSObject(trigger->GetChildScript(), &go->script, go, trigger, &go->scriptData);
        self->SetScript(go->script);
        BSObjectTriggerEvent(go->script, 41, (void *)value, 0, false);
    } else {
        DebugMsg("SOON TO BE ERROR! Animated Mech at x: %d y: %d z: %d has no child script. Thats bad\n", (int)position.x, (int)position.y, (int)ZOf(position));
        for (int i = 0; i < 9; i++)
            DebugMsg("(repeated for importance)! Animated Mech at x: %d y: %d z: %d has no child script. Thats bad\n", (int)position.x, (int)position.y, (int)ZOf(position));
    }
    return go;
}

static inline void SetSphereCenter(CVolSphere *sphere, const CVector3 &center) {
    sphere->center = center;
}

void *CreateCollisionVolume(TriggerObject *trigger, int value) {
    BSGO_Destructable *go = new BSGO_Destructable;
    AddObjectToList(go, &g_pBoxList);
    CCollisionVolume *node = new (g_pEnvModMechAllocator.GetFreeElement(1)) CCollisionVolume;
    CMatrix matrix;
    trigger->GetMatrix(matrix);
    IVolume *volume = 0;
    if (trigger->GetInt("ProximityType") == 0) {
        CVolSphere *sphere = AllocateSphereVolume();
        sphere->SetRadius(trigger->GetFloat("Proximity1"));
        SetSphereCenter(sphere, CVector3(0.0f, 0.0f, 0.0f));
        sphere->TransformedCopy(*sphere, matrix);
        volume = sphere;
    } else if (trigger->GetInt("ProximityType") == 2) {
        CVolBox *box = AllocateBoxVolume();
        box->SetWidth(trigger->GetFloat("Proximity1"));
        box->SetDepth(-trigger->GetFloat("Proximity3"));
        box->SetHeight(trigger->GetFloat("Proximity2"));
        box->SetCenter(CVector3(0.0f, 0.0f, 0.0f));
        box->SetBasis(CVector3(1.0f, 0.0f, 0.0f), CVector3(0.0f, 1.0f, 0.0f), CVector3(0.0f, 0.0f, 1.0f));
        box->TransformedCopy(*box, matrix);
        volume = box;
    }
    node->Init(volume, &matrix, (EClsnId)12);
    g_scene.Add(*node, 0);
    go->target.Assign(node);
    go->scriptData.hitPoints = trigger->GetInt("HitPoints");
    if (trigger->GetChildScript()) {
        CreateBSObject(trigger->GetChildScript(), &go->script, go, trigger, &go->scriptData.scriptState);
        node->SetScript(go->script);
        BSObjectTriggerEvent(go->script, 41, (void *)value, 0, false);
    } else {
        CVector3 position;
        trigger->GetPosition(position);
        DebugMsg("SOON TO BE ERROR! Mechanic at x: %d  y: %d  z: %d  has no child script.  Thats bad\n", (int)position.x, (int)position.y, (int)position.z);
        // The target emits nine additional diagnostic calls.
#define REPEAT DebugMsg("(repeated for importance)! Mechanic at x: %d  y: %d  z: %d  has no child script.  Thats bad\n", (int)position.x, (int)position.y, (int)position.z);
        REPEAT REPEAT REPEAT REPEAT REPEAT REPEAT REPEAT REPEAT REPEAT
#undef REPEAT
    }
    return go;
}

CThrownObject *CreateSpecialThrownObject(TriggerObject *trigger, int type, int value) {
    CStaticObject *base = CStaticObjectFactory::AllocateStaticObject(type, -1, 0);
    if (!base)
        return 0;
    CThrownObject *object = base->AsThrownObject();
    object->Init();
    object->SetCollisionId((EClsnId)18);
    g_scene.Add(*object, 0);
    if (trigger && trigger->GetChildScript()) {
            BSGO_Destructable *go = new BSGO_Destructable;
        go->target.Assign(object);
        go->proximityData[1] = 0;
        go->proximityData[0] = 0;
        go->proximityData[3] = 0;
        go->proximityData[2] = 0;
        go->scriptData.hitPoints = trigger->GetInt("HitPoints");
        CreateBSObject(trigger->GetChildScript(), &go->script, go, trigger, &go->scriptData.scriptState);
        object->SetScript(go->script);
        BSObjectTriggerEvent(go->script, 41, (void *)value, 0, false);
    }
    return object;
}

void DeleteSpecialThrownObject(CThrownObject *object) {
    object->CleanUp();
    BSObject *script = object->GetScriptObject();
    if (script) {
        BSGO_Basic *gameObject = script->gameObject.operator->();
        if (gameObject)
            delete gameObject;
        DestroyBSObject(script);
    }
    CStaticObjectFactory::DeallocateStaticObject(object);
}

// The script caller reads the script pointer at word two of this binding.
int *CreateRootHierObject(TriggerObject *trigger, int value, int, int type) {
    BSGO_Tank *go = new BSGO_Tank;
    AddObjectToList(go, &g_pTankList);
    CHierObject *object = CStaticObjectFactory::AllocateStaticObject(type, 0, 0)->AsHierObject();
    CTankObject *tank = object->AsHierTankObject();
    CMatrix matrix;
    trigger->GetMatrix(matrix);
    object->SetTMLocalToWorld(matrix);
    CVolBox *box = AllocateBoxVolume();
    CStaticMesh *mesh = object->model;
    CVector3 a, b, c, center;
    mesh->GetBasis(a, b, c);
    mesh->GetCenter(center);
    if (tank) {
        Length(a); // The result is unused in the original too.
        center.y += 0.1f * Length(c);
        center.z += -0.1f * Length(b);
        box->SetWidth(1.8f * Length(a));
        // The height is halved before storage.
        box->SetHeight(1.9f * Length(c));
        box->SetDepth(1.6f * Length(b));
    } else {
        box->SetWidth(2.0f * Length(a));
        box->SetHeight(2.0f * Length(c));
        box->SetDepth(2.0f * Length(b));
    }
    Normalize(a);
    Normalize(b);
    Normalize(c);
    box->SetBasis(a, b, c);
    box->SetCenter(center);
    object->SetLocalBoundingVolume((ISceneNode::EVolumeType)3, box);
    object->SetLocalBoundingVolume((ISceneNode::EVolumeType)0, box);
    CVolBox *world = AllocateBoxVolume();
    *world = *box;
    object->SetWorldBoundingVolume((ISceneNode::EVolumeType)3, world);
    object->SetWorldBoundingVolume((ISceneNode::EVolumeType)0, world);
    matrix.Ident();
    CVector3 position;
    trigger->GetPosition(position);
    object->Init(object, 0, 0, 0, position);
    g_scene.Add(*object, 0);
    go->target.Assign((ISubject *)object);
    go->proximityData[1] = 0;
    go->proximityData[0] = 0;
    go->proximityData[3] = 0;
    go->proximityData[2] = 0;
    go->scriptData.hitPoints = trigger->GetInt("HitPoints");
    CreateBSObject(trigger->GetChildScript(), &go->script, go, trigger, &go->scriptData.scriptState);
    object->SetScript(go->script);
    BSObjectTriggerEvent(go->script, 41, (void *)value, 0, false);
    if (tank) {
        tank->SetCollisionId((EClsnId)23);
        tank->AddWeapon(0, trigger->GetCRC("WeaponSlot1"));
        tank->AddWeapon(1, trigger->GetCRC("WeaponSlot2"));
        tank->AddWeapon(2, trigger->GetCRC("WeaponSlot3"));
        tank->InitAI();
    }
    ForceUpdateProximityTriggerStatus(go, true);
    return (int *)go;
}

void CreateSubHierObject(CHierObject *parent, int sub, int index, unsigned int attachment, int, int type) {
    BSObject *script = (BSObject *)parent->GetScriptObject();
    CHierObject *object = CStaticObjectFactory::AllocateStaticObject(type, sub, 0)->AsHierObject();
    void *tank = parent->AsHierTankObject();
    CVolBox *box = AllocateBoxVolume();
    CStaticMesh *mesh = object->model;
    CVector3 a, b, c, center;
    mesh->GetBasis(a, b, c);
    mesh->GetCenter(center);
    if (tank) {
        Length(a); // The result is unused in the original too.
        center.y += 0.1f * Length(c);
        center.z += -0.1f * Length(b);
        box->SetWidth(1.8f * Length(a));
        box->SetHeight(1.9f * Length(c));
        box->SetDepth(1.6f * Length(b));
    } else {
        box->SetWidth(2.0f * Length(a));
        box->SetHeight(2.0f * Length(c));
        box->SetDepth(2.0f * Length(b));
    }
    Normalize(a);
    Normalize(b);
    Normalize(c);
    box->SetBasis(a, b, c);
    box->SetCenter(center);
    object->SetLocalBoundingVolume((ISceneNode::EVolumeType)3, box);
    object->SetLocalBoundingVolume((ISceneNode::EVolumeType)0, box);
    CVolBox *world = AllocateBoxVolume();
    *world = *box;
    object->SetWorldBoundingVolume((ISceneNode::EVolumeType)3, world);
    object->SetWorldBoundingVolume((ISceneNode::EVolumeType)0, world);
    object->SetScript(script);
    CVector3 offset(0.0f, 0.0f, 0.0f);
    object->Init(parent, sub, index, attachment, offset);
}

void CreateSubHierAnimObject(CHierObject *parent, int sub, int index, unsigned int attachment, int, int type, int animation) {
    BSObject *script = (BSObject *)parent->GetScriptObject();
    CAnimObject *anim = g_AnimObjFactory.AllocateObject(animation, AnimClass);
    ISceneNode *node = (ISceneNode *)CStaticObjectFactory::AllocateStaticObject(type, sub, 0);
    CHierAnimObject *object = (CHierAnimObject *)node->AsHierObject();
    object->SetScript(script);
    g_scene.Add(*anim, (ISceneNode *)parent);
    CVector3 offset(0.0f, 0.0f, 0.0f);
    object->Init(parent, sub, index, attachment, offset, anim);
}

void SwapHierObject(CHierObject *object, int sub, int index) {
    int type = ((BSObject *)object->GetScriptObject())->nativeObject->GetChildType();
    CStaticMesh *mesh = CStaticObjectFactory::GetStaticMesh(type, index);
    MotionData *motion = CStaticObjectFactory::GetMotionData(type, index);
    ((CHierObject *)object->GetSubObject(sub))->SwapOut(mesh, motion);
}

void DestroySubHierObject(CHierObject *object, int sub) {
    ((CHierObject *)object->GetSubObject(sub))->CleanUp();
}

void *CreateDestructable(TriggerObject *trigger, int value, int type) {
    static const unsigned int CANISTER_LRG_CRC = GetStringCRC("1_global_Canister_Large");
    static const unsigned int CANISTER_MED_CRC = GetStringCRC("1_global_Canister_Medium");
    static const unsigned int CANISTER_SML_CRC = GetStringCRC("1_global_Canister_Small");
    if (type == CANISTER_LRG_CRC || type == CANISTER_MED_CRC || type == CANISTER_SML_CRC)
        return 0;
    BSGO_Destructable *go = new BSGO_Destructable;
    AddObjectToList(go, &g_pBoxList);
    CStaticObject *object = CStaticObjectFactory::AllocateStaticObject(type, -1, 0);
    CMatrix matrix;
    trigger->GetMatrix(matrix);
    object->SetTMLocalToWorld(matrix);
    CVolBox *box = AllocateBoxVolume();
    CStaticMesh *mesh = object->model;
    CVector3 a, b, c;
    mesh->GetBasis(a, b, c);
    box->SetWidth(2.0f * Length(a));
    box->halfHeight = 2.0f * Length(c) * 0.5f;
    box->SetDepth(2.0f * Length(b));
    Normalize(a);
    Normalize(b);
    Normalize(c);
    box->SetBasis(a, b, c);
    CVector3 center;
    mesh->GetCenter(center);
    box->SetCenter(center);
    object->SetLocalBoundingVolume((ISceneNode::EVolumeType)3, box);
    object->SetLocalBoundingVolume((ISceneNode::EVolumeType)0, box);
    CVolBox *world = AllocateBoxVolume();
    *world = *box;
    object->SetWorldBoundingVolume((ISceneNode::EVolumeType)3, world);
    object->SetWorldBoundingVolume((ISceneNode::EVolumeType)0, world);
    object->Init();
    g_scene.Add(*object, 0);
    go->target.Assign(object);
    go->proximityData[1] = 0;
    go->proximityData[0] = 0;
    go->proximityData[3] = 0;
    go->proximityData[2] = 0;
    if (trigger->HasField("HitPoints"))
        go->scriptData.hitPoints = trigger->GetInt("HitPoints");
    else
        go->scriptData.hitPoints = 1.0f;
    if (trigger->GetChildScript()) {
        CreateBSObject(trigger->GetChildScript(), &go->script, go, trigger, &go->scriptData.scriptState);
        object->SetScript(go->script);
        BSObjectTriggerEvent(go->script, 41, (void *)value, 0, true);
    } else {
        CVector3 position;
        trigger->GetPosition(position);
        DebugMsg("SOON TO BE ERROR! Mechanic at x: %d  y: %d  z: %d  has no child script.  Thats bad\n", (int)position.x, (int)position.y, (int)position.z);
        // The target emits nine additional diagnostic calls.
#define REPEAT DebugMsg("(repeated for importance)! Mechanic at x: %d  y: %d  z: %d  has no child script.  Thats bad\n", (int)position.x, (int)position.y, (int)position.z);
        REPEAT REPEAT REPEAT REPEAT REPEAT REPEAT REPEAT REPEAT REPEAT
#undef REPEAT
    }
    ForceUpdateProximityTriggerStatus(go, true);
    return go;
}

void *CreatePowerup(TriggerObject *trigger, int index, int value) { return CreateDestructable(trigger, index, value); }

void *CreatePlayer(TriggerObject *trigger, int index) {
    CPlayerObject *player = g_pPlayers[index];
    BSGO_Player *go = &player->scriptObject;
    CMatrix matrix;
    trigger->GetMatrix(matrix);
    player->SetTMLocalToWorld(matrix);
    go->sceneNode = player;
    go->proximityData[1] = 0;
    go->proximityData[0] = 0;
    go->proximityData[3] = 0;
    go->proximityData[2] = 0;
    if (g_bInMultiplayerMode) {
        SMPPlayerSlot *slot = (SMPPlayerSlot *)g_GameSettings.profile->unknown_3201c;
        slot += player->GetPlayerIndex();
        go->scriptData.hitPoints = ((PlayerSetup *)slot)->players[0].data.maxHealth;
    } else
        go->scriptData.hitPoints = trigger->GetInt("HitPoints");
    CreateBSObject(trigger->GetChildScript(), &go->script, go, trigger, &go->scriptData.scriptState);
    player->SetScript(go->script);
    if (g_bInMultiplayerMode)
        BSObjectTriggerEvent(go->script, 41, 0, 0, true);
    else
        BSObjectTriggerEvent(go->script, 41, 0, 0, false);
    player->InitAI();
    return go;
}

void *BSGO_Destructable::operator new(unsigned int) { return g_pObjectAllocators[0].GetFreeElement(1); }
void *BSGO_Soldier::operator new(unsigned int) { return g_pObjectAllocators[1].GetFreeElement(1); }
void *BSGO_Tank::operator new(unsigned int) { return g_pObjectAllocators[1].GetFreeElement(1); }
void *BSGO_Anim::operator new(unsigned int) { return g_pObjectAllocators[1].GetFreeElement(1); }
void BSGO_Destructable::operator delete(void *p) { g_pObjectAllocators[0].FreeElement(p); }
void BSGO_Soldier::operator delete(void *p) { g_pObjectAllocators[1].FreeElement(p); }
void BSGO_Tank::operator delete(void *p) { g_pObjectAllocators[1].FreeElement(p); }
void BSGO_Anim::operator delete(void *p) { g_pObjectAllocators[1].FreeElement(p); }

void BSGO_Soldier::Destroy() {
    g_numActiveSoldiers--;
    WeakPtr<CSoldierObject, 8> *b = &target;
    RemoveObjectFromList(this, &g_pGermanList);
    ISceneNode *node = (ISceneNode *)b->GetSubject();
    g_scene.Remove(*node);
    ((CAnimObject *)b->GetSubject())->CleanUp();
    g_AnimObjFactory.ReleaseObject((CAnimObject *)b->GetSubject());
    DestroyBSObject(script);
    script = 0;
    target.Assign(0);
    delete this;
}

void BSGO_Anim::Destroy() {
    RemoveObjectFromList(this, &g_pAnimatedMechList);
    WeakPtr<CAnimObject, 8> *b = &target;
    ISceneNode *node = (ISceneNode *)b->GetSubject();
    g_scene.Remove(*node);
    ((CAnimObject *)b->GetSubject())->CleanUp();
    g_AnimObjFactory.ReleaseObject((CAnimObject *)b->GetSubject());
    DestroyBSObject(script);
    script = 0;
    target.Assign(0);
    delete this;
}

void BSGO_Tank::Destroy() {
    RemoveObjectFromList(this, &g_pTankList);
    WeakPtr<CHierObject, 8> *b = &target;
    g_scene.Remove(*((ISceneNode *)b->GetSubject()));
    ((CHierObject *)b->GetSubject())->CleanUp();
    DestroyBSObject(script);
    script = 0;
    target.Assign(0);
    delete this;
}

void BSGO_Destructable::Destroy() {
    RemoveObjectFromList(this, &g_pBoxList);
    WeakPtr<ISceneNode, 8> *b = &target;
    g_scene.Remove(*b->Get());
    IVolume *local = b->Get()->GetLocalBoundingVolume((ISceneNode::EVolumeType)3);
    if (local)
        FreeBoxVolume(local);
    IVolume *world = b->Get()->GetWorldBoundingVolume((ISceneNode::EVolumeType)3);
    if (world && world != local)
        FreeBoxVolume(world);

    switch (script->nativeObject->GetNativeBindingType()) {
    case 2:
        {
            WeakPtr<ISceneNode, 8> *current = &target;
            g_pEnvModMechAllocator.FreeElement(current->Get());
        }
        break;
    case 1:
    case 4:
        {
            WeakPtr<ISceneNode, 8> *current = &target;
            CStaticObjectFactory::DeallocateStaticObject((CStaticObject *)current->Get());
        }
        break;
    }
    DestroyBSObject(script);
    script = 0;
    target.Assign(0);
    delete this;
}

void BSGO_Player::Destroy() {
    ((CPlayerObject *)sceneNode)->CleanUp();
    DestroyBSObject(script);
    script = 0;
    sceneNode = 0;
}

void AddObjectToList(BSGO_Basic *object, BSGO_Basic **head) {
    if (*head)
        (*head)->previous = object;
    object->next = *head;
    object->previous = 0;
    *head = object;
}
void RemoveObjectFromList(BSGO_Basic *object, BSGO_Basic **head) {
    if (object->previous)
        object->previous->next = object->next;
    if (object->next)
        object->next->previous = object->previous;
    if (*head == object)
        *head = object->next;
}

void DelayDestroyObject(BSGO_Basic *object) {
    AddObjectToDestroyList(object);
    if (object->script) {
        object->script->queueIdentity = ~0U;
        if (object->script && object->script->nativeObject && object->script->nativeObject->scriptObject)
            BSObjectTriggerEvent(object->script->nativeObject->scriptObject, 380, 0, 0, true);
    }
}

void AddObjectToDestroyList(BSGO_Basic *object) {
    if (object->GetSceneNode())
        ((IDestructible *)object->GetSceneNode())->MarkForDestruction(2);
}

void DestroySingleQueueElement() {
    BSGO_Basic *object = g_pDelayDestroyList[g_delayDestroyHead].object;
    BSSendMessage(264, object->script, object->script->nativeObject, object->script, object->script);
    object->Destroy();
    g_pDelayDestroyList[g_delayDestroyHead].frame = 0;
    g_pDelayDestroyList[g_delayDestroyHead].object = 0;
    g_delayDestroyHead++;
    if (g_delayDestroyHead > 9)
        g_delayDestroyHead = 0;
}

void *AllocateAnimatedVolume() { return g_pAnimatedVolumeAllocator.GetFreeElement(1); }
void FreeAnimatedVolume(void *volume) { g_pAnimatedVolumeAllocator.FreeElement(volume); }

CVolBox *AllocateBoxVolume() {
    return new (g_pVolumeAllocator.GetFreeElement(1)) CVolBox;
}

void FreeBoxVolume(void *volume) { g_pVolumeAllocator.FreeElement(volume); }

CVolSphere *AllocateSphereVolume() {
    return new (g_pVolumeAllocator.GetFreeElement(1)) CVolSphere;
}

void FreeSphereVolume(void *volume) { g_pVolumeAllocator.FreeElement(volume); }

// Asks the soldiers farthest from the player to remove themselves when there is not room for
// `wanted` more. The event number is the original constant; its name is not known.
void NonVisDestructFarthestSoldiers(int wanted) {
    int excess = wanted - (g_maxActiveSoldiers - g_numActiveSoldiers);
    if (excess > 0) {
        int count = 0;
        float best = 0.0f; // Never read: the loop resets it. Inferred from the literal order and register use.
        DebugMsg("-----The maximum number of soldiers in existance has been reached.\n");
        DebugMsg("-----This number is currently %d.  It is controled by commondata.crp\n", g_maxActiveSoldiers);
        DebugMsg("-----Attempting to remove %d soldiers\n", excess);
        float distances[128];
        CVector3 playerPosition;
        CVector3 position;
        CSoldierObject *soldiers[128];
        ((ISceneNode *)g_scene.GetPlayer(0))->GetPosition(playerPosition);
        for (BSGO_Basic *object = g_pGermanList; object; object = object->next, count++) {
            CSoldierObject *soldier = (CSoldierObject *)object->GetSceneNode();
            if (soldier->nonVisDestructDisabled) {
                count--;
                continue;
            }
            soldier->GetPosition(position);
            position -= playerPosition;
            soldiers[count] = soldier;
            float distance = position.x * position.x + position.y * position.y;
            distance += position.z * position.z;
            distances[count] = distance;
        }
        float limit = 1e35f;
        int removed = 0;
        while (removed < excess) {
            CSoldierObject *farthest = 0;
            best = 0.0f;
            for (int i = 0; i < count; i++) {
                if (distances[i] <= best || distances[i] >= limit)
                    continue;
                farthest = soldiers[i];
                best = distances[i];
            }
            limit = best;
            if (farthest) {
                if (BSObjectTriggerEvent((BSObject *)farthest->GetScriptObject(), 42, 0, 0, true)) {
                    removed++;
                    DebugMsg("-----I found a suitable candidate.\n");
                }
            } else {
                DebugMsg("WARNING:WARNING: I tried to NonVisDestruct %d soldiers because there\n", excess);
                DebugMsg("WARNING:WARNING: are too many in existance, but I was only able to\n");
                DebugMsg("WARNING:WARNING: NonVisDestruct %d soldiers.  I'll try again later\n", removed);
                break;
            }
        }
    }
}
