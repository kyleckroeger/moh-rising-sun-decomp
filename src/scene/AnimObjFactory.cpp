// AI-assisted reconstruction from GR8E69 AnimObjFactory.cpp, with Medal of Honor: Frontline as a semantic reference. See
// docs/SceneObjects.md.
#include "profile.h"
#include "EAGLGCBuffer.h"
#include "EAGLDrawObject.h"
#include "MorphNames.h"
#include <map>
#include "DwiContainers.h"
#include "Sphere.h"
#include "VolFrustum.h"
#include "SoldierHands.h"
#include "CRC.h"
#include "SceneObjects.h"
#include "AIFilterGlobal.h"
#include "AnimatedPlayer.h"
#include "AnimFactoryDefinition.h"
#include "CharacterCollisionData.h"
#include "CharacterTask.h"
#include "DwiNew.h"
#include "EAGLDynamicLoader.h"
#include "GameSettings.h"
#include "PlayerWeaponObject.h"
#include "SerializeInput.h"
#include "StaticMesh.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

inline void *operator new[](unsigned int size, const char *label) { return DWI_alloc(label, size, 1024); }
extern int g_bInMultiplayerMode;
extern int g_NumBotsCreated;
void *GetBotMem();
void *TLT_LoadFromRepository(const char *, int *, bool *);
CVolSphere *AllocateSphereVolume();
long long MathFunRandomI64(long long, long long);

// Construction only; BotConstruction.h and AIBot.h have the class's views.
class CBotObject : public CSoldierObject {
  public:
    CBotObject();
    virtual ~CBotObject();
};

static int g_staticObjCount = 0;

static int CompareObjectDefinitions(const void *lhs, const void *rhs) {
    int a = (int)((const CAnimObjDef *)lhs)->id;
    int b = (int)((const CAnimObjDef *)rhs)->id;
    if (a < b)
        return -1;
    return a > b;
}

CAnimObjectFactory::CAnimObjectFactory() : definitions(0), definitionCount(0) {
    dwi::Allocate(loaders, 128);
}

void CAnimObjectFactory::Init() {
    int count = 0;
    LevelFileContentsStruct_ *entry;
    entry = TLT_FindNextResourceByType((TLTResourceID)22, 0);
    while (entry) {
        count++;
        entry = TLT_FindNextResourceByType((TLTResourceID)22, entry);
    }
    entry = TLT_FindNextResourceByType((TLTResourceID)23, 0);
    while (entry) {
        count++;
        entry = TLT_FindNextResourceByType((TLTResourceID)23, entry);
    }
    entry = TLT_FindNextResourceByType((TLTResourceID)33, 0);
    while (entry) {
        count++;
        entry = TLT_FindNextResourceByType((TLTResourceID)33, entry);
    }
    definitionCount = count;
    entry = TLT_FindNextResourceByType((TLTResourceID)24, 0);
    while (entry) {
        const char *name = (const char *)entry->data[1]->value;
        if (name && !strcasecmp(name + (strlen(name) - 3), "msh"))
            g_staticObjCount++;
        entry = TLT_FindNextResourceByType((TLTResourceID)24, entry);
    }
    if (count > 0) {
        definitions = new ("source/object/AnimObjFactory.cpp:201") CAnimObjDef[count];
        count = 0;
        entry = TLT_FindNextResourceByType((TLTResourceID)22, 0);
        while (entry) {
            InitAnimObject(entry, count);
            count++;
            entry = TLT_FindNextResourceByType((TLTResourceID)22, entry);
        }
        entry = TLT_FindNextResourceByType((TLTResourceID)23, 0);
        while (entry) {
            InitLightAnimObject(entry, count);
            count++;
            entry = TLT_FindNextResourceByType((TLTResourceID)23, entry);
        }
        entry = TLT_FindNextResourceByType((TLTResourceID)33, 0);
        while (entry) {
            InitPlayerWeapon(entry, count);
            count++;
            entry = TLT_FindNextResourceByType((TLTResourceID)33, entry);
        }
    }
    qsort(definitions, definitionCount, sizeof(CAnimObjDef), CompareObjectDefinitions);

    entry = TLT_FindNextResourceByType((TLTResourceID)27, 0);
    int limit = entry->data[46]->value;
    if (limit <= 0)
        limit = 15;
    soldiers.Init(g_aigAIFilterGlobalObject.field10, limit, 0.0f);
    limit = entry->data[56]->value;
    if (limit <= 0)
        limit = 5;
    animated.Init(736, limit, 0.0f);
    limit = entry->data[57]->value;
    if (limit <= 0)
        limit = 6;
    weapons.Init(1096, limit, 0.0f);
    players.Init(g_aigAIFilterGlobalObject.field10, 4, 0.0f);

    entry = TLT_FindNextResourceByType((TLTResourceID)10, 0);
    while (entry) {
        const char *name = (const char *)entry->data[0]->value;
        Resource::Pointer<EALA::Character::State> state = EALA::Character::State::Load(name);
        if (!(EALA::Character::State *)state) {
            char message[512];
            sprintf(message, "WARN: Failed to load anim state load graph %s\n", name);
        }
        entry = TLT_FindNextResourceByType((TLTResourceID)10, entry);
    }
    ReleaseDynamicLoaders();
}

void CAnimObjectFactory::Reset() {
    soldiers.Reset();
    animated.Reset();
    weapons.Reset();
    players.Reset();
}

void CAnimObjectFactory::Shutdown() {
    EALA::Character::State::UnloadAll();
    soldiers.Shutdown();
    animated.Shutdown();
    weapons.Shutdown();
    players.Shutdown();
    for (unsigned int i = 0; i < definitionCount; i++) {
        definitions[i].body = 0;
        definitions[i].head = 0;
        if (definitions[i].helmet) {
            delete definitions[i].helmet;
            definitions[i].helmet = 0;
        }
    }
    delete[] definitions;
    definitions = 0;
}

void CAnimObjectFactory::LoadSkeleton(LevelFileContentsStruct_ *contents, CAnimObjDef *definition) {
    definition->skeleton = EALA::Character::SkeletonData::Alloc((const char *)contents->data[0]->value);
}

void CAnimObjectFactory::LoadBody(LevelFileContentsStruct_ *contents, CAnimObjDef *definition) {
    definition->body = EALA::Character::Mesh::Alloc((const char *)contents->data[1]->value, true);
    for (int i = 0; i < contents->data[21]->count; i++) {
        const char *name = (const char *)contents->data[21]->values[i];
        if (name)
            definition->body->Hide(name);
    }
}

void CAnimObjectFactory::LoadHead(LevelFileContentsStruct_ *contents, CAnimObjDef *definition) {
    const char *file = (const char *)contents->data[3]->value;
    if (file) {
        definition->head = EALA::Character::Mesh::Alloc(file, true);
        for (int i = 0; i < contents->data[21]->count; i++) {
            const char *name = (const char *)contents->data[21]->values[i];
            if (name)
                definition->head->Hide(name);
        }
    }
}

void CAnimObjectFactory::LoadTextures(LevelFileContentsStruct_ *contents, unsigned int table, EALA::Resource::Pointer<EALA::Character::Mesh> &mesh) {
    if (mesh) {
        for (int i = 0; i < contents->data[table]->count; i++) {
            const char *name = (const char *)contents->data[table]->values[i];
            if (name) {
                int size;
                ShapeFile *file = (ShapeFile *)TLT_LoadFileFromLevelBigFile(name, &size);
                mesh->Bind(file);
            }
        }
    }
}

// The range map lives only for the in-place read. See State.cpp.
static inline CollisionData *ReadCollision(Serialize::In &stream) {
    CollisionData *data;
    {
        Serialize::In::Ranges ranges;
        stream.ranges = &ranges;
        data = (CollisionData *)stream.base;
        stream.start(data, CollisionData::size_of(data->count), 4);
        data->DoSerialize(stream);
        stream.finish(data);
        stream.ranges = 0;
    }
    return data;
}

// On a missing choice the original reads the table pointer again for the
// hard slot. Limit the qualified access to the difficulty lookup.
static inline const char *DifficultyName(TLTResourceEntry **const volatile &table, int index) {
    return (const char *)table[index]->value;
}

void CAnimObjectFactory::LoadCollisionData(LevelFileContentsStruct_ *level, CAnimObjDef *def, bool light) {
    int slot[3];
    if (light) {
        slot[0] = 5;
        slot[1] = 6;
        slot[2] = 4;
    } else {
        slot[0] = 12;
        slot[1] = 13;
        slot[2] = 11;
    }
    if (level->data[slot[2]]->value) {
        const char *name;
        if (!g_bInMultiplayerMode) {
            switch (g_GameSettings.Get_currentDifficulty()) {
            case 1:
                name = DifficultyName(level->data, slot[0]);
                break;
            case 2:
                name = DifficultyName(level->data, slot[1]);
                break;
            default:
                DebugMsg("Unknown difficulty level.  Assuming Level Hard\n");
            case 3:
                name = DifficultyName(level->data, slot[2]);
                break;
            }
            if (!name)
                name = (const char *)level->data[slot[2]]->value;
        } else {
            name = (const char *)level->data[slot[0]]->value;
        }
        int size;
        bool cached;
        char *bytes = (char *)TLT_LoadFromRepository(name, &size, &cached);
        if (!cached) {
            Serialize::In stream(bytes, size);
            bytes = (char *)ReadCollision(stream);
        }
        def->collision = (CollisionData *)bytes;
    } else {
        def->collision = 0;
    }
}

void CAnimObjectFactory::LoadPlayerWeapon(LevelFileContentsStruct_ *contents, CAnimObjDef *definition) {
    definition->skeleton = EALA::Character::SkeletonData::Alloc((const char *)contents->data[0]->value);
    definition->body = EALA::Character::Mesh::Alloc((const char *)contents->data[1]->value, true);
    LoadTextures(contents, 5, definition->body);
}

void CAnimObjectFactory::InitAnimObject(LevelFileContentsStruct_ *level, int index) {
    CAnimObjDef *def = definitions + index;
    definitions[index].contents = level;
    definitions[index].id = level->data[14]->value;
    definitions[index].value24 = level->data[6]->value;
    LoadSkeleton(level, def);
    LoadBody(level, def);
    LoadHead(level, def);
    LoadTextures(level, 2, def->body);
    LoadTextures(level, 4, def->head);
    LoadTextures(level, 22, def->body);
    if (level->data[7]->value) {
        int size;
        bool cached;
        bool loaded = false;
        if (g_cheats.unknown_18 && g_staticObjCount > 0) {
            int which = MathFunRandomI64(1, g_staticObjCount);
            int count = 1;
            LevelFileContentsStruct_ *entry = TLT_FindNextResourceByType((TLTResourceID)24, 0);
            while (entry) {
                const char *name = (const char *)entry->data[1]->value;
                if (name && !strcasecmp(name + (strlen(name) - 3), "msh")) {
                    if (count >= which)
                        break;
                    ++count;
                }
                entry = TLT_FindNextResourceByType((TLTResourceID)24, entry);
            }
            if (entry) {
                StaticMesh *mesh = (StaticMesh *)TLT_LoadFromRepository((const char *)entry->data[1]->value, &size, &cached);
                definitions[index].helmet = new ("source/object/AnimObjFactory.cpp:608") CStaticMesh(mesh, !cached);
                loaded = true;
            }
        }
        if (!loaded) {
            StaticMesh *mesh = (StaticMesh *)TLT_LoadFromRepository((const char *)level->data[7]->value, &size, &cached);
            definitions[index].helmet = new ("source/object/AnimObjFactory.cpp:618") CStaticMesh(mesh, !cached);
        }
    } else {
        definitions[index].helmet = 0;
    }
    definitions[index].offset.x = FactoryValue(level->data[8]);
    definitions[index].offset.y = FactoryValue(level->data[9]);
    definitions[index].offset.z = FactoryValue(level->data[10]);
    LoadCollisionData(level, def, false);
    if (level->data[23]->count > 0 && !(FactoryValue(level->data[23]) <= 0.0f))
        definitions[index].scale = FactoryValue(level->data[23]);
    else
        definitions[index].scale = 1.0f;
}

static inline float Optional(TLTResourceEntry *entry) {
    return entry->count > 0 ? FactoryValue(entry) : 0.0f;
}

void CAnimObjectFactory::InitLightAnimObject(LevelFileContentsStruct_ *level, int index) {
    CAnimObjDef *def = definitions + index;
    def->contents = level;
    def->id = level->data[3]->value;
    def->skeleton = SkeletonData::Alloc((const char *)level->data[0]->value);
    def->body = Mesh::Alloc((const char *)level->data[1]->value, true);
    LoadTextures(level, 2, def->body);
    def->value24 = -1;
    def->value20 = -1;
    if (level->data[9]->count > 0)
        def->visible = level->data[9]->value;
    else
        def->visible = 0;
    def->radius = Optional(level->data[10]);
    def->z = Optional(level->data[11]);
    def->y = Optional(level->data[12]);
    LoadCollisionData(level, def, true);
    if (level->data[8]->count > 0 && !(FactoryValue(level->data[8]) <= 0.0f))
        def->scale = FactoryValue(level->data[8]);
    else
        def->scale = 1.0f;
    for (int i = 0; i < level->data[7]->count; i++) {
        const char *name = (const char *)level->data[7]->values[i];
        if (name)
            def->body->Hide(name);
    }
}

void CAnimObjectFactory::InitPlayerWeapon(LevelFileContentsStruct_ *contents, int index) {
    definitions[index].contents = contents;
    definitions[index].id = contents->data[9]->value;
    definitions[index].value24 = -1;
    LoadPlayerWeapon(contents, &definitions[index]);
    definitions[index].value20 = -1;
    definitions[index].collision = 0;
}

CAnimObject *CAnimObjectFactory::AllocateObject(unsigned int id, EObjectClass kind) {
    if (id == 0xa55dda2d || id == 0x9d4e6449 || id == 0x83674487)
        return 0;
    CAnimObjDef key;
    key.id = id;
    CAnimObjDef *def = (CAnimObjDef *)bsearch(&key, definitions, definitionCount,
                                                            sizeof(CAnimObjDef), CompareObjectDefinitions);
    if (!def)
        return 0;
    CAnimObject *object = 0;
    // As in the original, the caller must pass a supported class.
    switch (kind) {
    case AnimClass: {
        CAnimObject *anim = 0;
        if (!animated.AllocateGameObject(anim))
            return 0;
        object = anim;
        break;
    }
    case SoldierClass: {
        CSoldierObject *soldier = 0;
        if (!soldiers.AllocateGameObject(soldier))
            return 0;
        object = soldier;
        break;
    }
    case BotClass:
        object = new (GetBotMem()) CBotObject;
        g_NumBotsCreated++;
        break;
    case PlayerClass: {
        CAnimatedPlayer *player = 0;
        if (!players.AllocateGameObject(player))
            return 0;
        object = player;
        break;
    }
    case WeaponClass: {
        CPlayerWeaponObject *weapon = 0;
        if (!weapons.AllocateGameObject(weapon))
            return 0;
        weapon->InitProperties(def->contents);
        object = weapon;
        break;
    }
    }
    if (def->skeleton.IsValid())
        object->GetSkeleton()->Bind(def->skeleton);
    object->Init();
    object->BindMesh(def->body);
    object->BindLocationCollision(def->collision);
    object->scale = def->scale;
    object->alwaysVisible = def->visible;
    if (kind == SoldierClass || kind == BotClass) {
        CSoldierObject *soldier = (CSoldierObject *)object;
        soldier->field_f74 = def->value20;
        soldier->BindHeadMesh(def->head);
        soldier->AttachMesh(def->helmet, "head", 0);
        soldier->SetHelmetOffset(def->offset);
        if (def->contents->data[15]->value) {
            soldier->helmetDamageScale = def->contents->data[17]->value * 0.01f;
            soldier->helmetChance = def->contents->data[18]->value;
            soldier->field_1054 = def->contents->data[16]->value;
        }
        soldier->shadow.enabled = !def->contents->data[19]->value;
    }
    if (kind == PlayerClass) {
        CAnimatedPlayer *player = (CAnimatedPlayer *)object;
        player->field_f74 = def->value20;
        player->BindHeadMesh(def->head);
        player->AttachMesh(def->helmet, "head", 0);
        player->SetHelmetOffset(def->offset);
    } else if (kind == AnimClass) {
        if (def->radius != 0.0f) {
            object->SetCollisionId((EClsnId)26);
            CVolSphere *sphere = AllocateSphereVolume();
            sphere->SetRadius(def->radius);
            CVector3 center(0.0f, def->y, def->z);
            sphere->center = center;
            object->SetLocalBoundingVolume((ISceneNode::EVolumeType)0, sphere);
            object->SetWorldBoundingVolume((ISceneNode::EVolumeType)0, AllocateSphereVolume());
        } else {
            object->SetCollisionId((EClsnId)-1);
        }
    }
    DebugMsg("*** Animation Object Factory Allocation, type: %d, addr: 0x%08x\n", kind, object);
    return object;
}

void CAnimObjectFactory::ReleaseObject(CAnimObject *object) {
    if (object) {
        DebugMsg("*** Animation Object Factory Release, addr: 0x%08x bsobject: %p\n", object, object->GetScriptObject());
        object->Shutdown();
        object->IGO_Destroy();
    }
}

void CAnimObjectFactory::AddDynamicLoaderToRelease(EAGL::DynamicLoader *loader) { loaders.push_back(loader); }

void CAnimObjectFactory::ReleaseDynamicLoaders() {
    while (loaders.size()) {
        EAGL::DynamicLoader *loader = loaders.back();
        loaders.pop_back();
        loader->Release();
    }
}
