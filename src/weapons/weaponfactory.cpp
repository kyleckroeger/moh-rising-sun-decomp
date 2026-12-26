// AI-assisted reconstruction from GR8E69 weaponfactory.cpp; see docs/Weapons.md and
// docs/research/frontline-gameplay.md.
#include "profile.h"
#include <map>
#include <string>
#include "Bullet.h"
#include "Sphere.h"
#include "GameObjects.h"
#include "WeaponFactory.h"
#include "IDestructible.h"
#include "ParameterFile.h"
#include "Sprite.h"
#include "StaticMesh.h"
#include "Weapon.h"

struct PickupInfo;
class CStaticObjectFactory {
  public:
    static CStaticObject *AllocateStaticObject(int, int, PickupInfo *);
    static void DeallocateStaticObject(CStaticObject *);
};
void *TLT_LoadFromRepository(const char *, int *, bool *);
inline void *operator new[](unsigned int size, const char *label) { return DWI_alloc(label, size, 1024); }

CStaticObject *g_pStaticObjectMuzzleFlashNPC = 0;
CStaticObject *g_pStaticObjectMuzzleFlashPlayer = 0;

CWeaponFactory::CWeaponFactory() { initialized = 0; }

void CWeaponFactory::Init() {
    LoadWeaponParameters();
    LoadWeaponGUISprites();
    LoadWeaponObjects();
    objects.Init(976, 150, 0.0f);
    initialized = 1;
    g_pStaticObjectMuzzleFlashNPC = CStaticObjectFactory::AllocateStaticObject(0xb095be01, -1, 0);
    g_pStaticObjectMuzzleFlashPlayer = CStaticObjectFactory::AllocateStaticObject(0xae37da9c, -1, 0);
}

void CWeaponFactory::Reset() {
    objects.Reset();
    g_pStaticObjectMuzzleFlashNPC = CStaticObjectFactory::AllocateStaticObject(0xb095be01, -1, 0);
    g_pStaticObjectMuzzleFlashPlayer = CStaticObjectFactory::AllocateStaticObject(0xae37da9c, -1, 0);
}

void CWeaponFactory::Shutdown() {
    CStaticObjectFactory::DeallocateStaticObject(g_pStaticObjectMuzzleFlashNPC);
    CStaticObjectFactory::DeallocateStaticObject(g_pStaticObjectMuzzleFlashPlayer);
    g_pStaticObjectMuzzleFlashNPC = 0;
    g_pStaticObjectMuzzleFlashPlayer = 0;
    DeleteWeaponGUISprites();
    DeleteWeaponParameters();
    properties.clear();
    delete[] meshes;
    meshes = 0;
    objects.Shutdown();
    initialized = 0;
}

CWeapon *CWeaponFactory::CreateWeapon(int type, ISceneNode *owner, int ammo) {
    CWeapon *weapon;
    if (!objects.AllocateGameObject(weapon)) return 0;
    WeaponProperties_struct *props = properties.find(type)->second;
    weapon->Init(type, props, owner, ammo);
    return weapon;
}
WeaponProperties_struct *CWeaponFactory::GetWeaponPropertiesByCRC(int crc, int *index) {
    *index = -1;
    PropertyMap::iterator it = properties.find(crc);
    if (it != properties.end()) return it->second;
    return 0;
}
CWeapon *CWeaponFactory::CreateWeaponByCRC(int crc, ISceneNode *owner, int ammo) {
    int index = 0;
    WeaponProperties_struct *props = GetWeaponPropertiesByCRC(crc, &index);
    if (!props) {
        if (!crc) return 0;
        props = properties.begin()->second;
    }
    CWeapon *weapon;
    if (!objects.AllocateGameObject(weapon)) return 0;
    weapon->Init(crc, props, owner, ammo);
    return weapon;
}

void CWeaponFactory::DestroyWeapon(CWeapon *weapon) {
    weapon->Shutdown();
    ((IDestructible *)weapon)->MarkForDestruction(1);
}

// Descriptive stand-in for the labelled allocation operator.
static inline void *Allocate(unsigned int size, const char *label) { return DWI_alloc(label, size, 1024); }

void CWeaponFactory::LoadWeaponParameters() {
    LevelFileContentsStruct_ *settings = TLT_FindNextResourceByType((TLTResourceID)25, 0);
    char *file;
    if (g_bInMultiplayerMode) {
        file = (char *)TLT_LoadFileFromLevelBigFile(settings->data[6]->text, 0);
    } else {
        switch (g_GameSettings.Get_currentDifficulty()) {
        case 2:
            file = (char *)TLT_LoadFileFromLevelBigFile(settings->data[4]->text, 0);
            break;
        case 3:
            file = (char *)TLT_LoadFileFromLevelBigFile(settings->data[5]->text, 0);
            break;
        default:
            DebugMsg("Unknown difficulty level.  Assuming Easy... \n");
        case 1:
            file = (char *)TLT_LoadFileFromLevelBigFile(settings->data[3]->text, 0);
            break;
        }
    }
    memcpy(&count, file, 4);
    short offset = 12;
    for (int read = 0; read < count;) {
        short type;
        memcpy(&type, file + offset, 2);
        offset += 2;
        switch (type) {
        case 1: {
            short index;
            memcpy(&index, file + offset, 2);
            offset += 2;
            const WeaponProperties_struct *source = (const WeaponProperties_struct *)(file + offset);
            int crc = source->crc;
            if (properties.find(crc) == properties.end()) {
                WeaponProperties_struct *record = (WeaponProperties_struct *)Allocate(sizeof(*record), "source/weapons/weaponfactory.cpp:328");
                properties.insert(_STL::make_pair(crc, record));
                memcpy(record, file + offset, sizeof(*record));
            }
            offset += sizeof(WeaponProperties_struct);
            read++;
            break;
        }
        case 2:
            offset += sizeof(ProjectileBulletProperties_struct) + 2;
            break;
        case 3:
            offset += sizeof(ThrownBulletProperties_struct) + 2;
            break;
        }
    }
    TLT_CloseFile(file);
}

void CWeaponFactory::LoadWeaponGUISprites() {
    char path[64];
    typedef PropertyMap::iterator Iterator;
    for (Iterator it = properties.begin(); it != properties.end(); ++it) {
        WeaponProperties_struct *record = (*it).second;
        const char *name = record->iconName;
        record->icon = 0;
        if (name[0]) {
            for (Iterator other = properties.begin(); other != it; ++other) {
                if (!strcmp(name, (*other).second->iconName)) {
                    record->icon = (*other).second->icon;
                    break;
                }
            }
            if (!record->icon) {
                strcpy(path, "data\\");
                strcpy(path + 5, name);
                record->icon = new ("source/weapons/weaponfactory.cpp:400") CSprite(name, CSprite::SpriteLoadUnknown1);
            }
        }
    }
}

void CWeaponFactory::LoadWeaponObjects() {
    typedef _STL::map<_STL::string, CStaticMesh *> MeshMap;
    typedef PropertyMap::iterator Iterator;
    MeshMap unique;
    Iterator it = properties.begin();
    for (; it != properties.end(); ++it) {
        _STL::string name((*it).second->modelName);
        if (unique.find(name) == unique.end()) unique[name] = 0;
    }
    meshes = new ("source/weapons/weaponfactory.cpp:433") CStaticMesh[unique.size()];
    int next = 0;
    for (it = properties.begin(); it != properties.end(); ++it) {
        _STL::string name((*it).second->modelName);
        MeshMap::iterator found = unique.find(name);
        if (!(*found).second) {
            bool inRepository;
            void *data = TLT_LoadFromRepository((*it).second->modelName, 0, &inRepository);
            if (data) {
                meshes[next].Init(data, !inRepository);
                (*found).second = &meshes[next];
                (*it).second->model = &meshes[next];
                next++;
            }
        } else {
            (*it).second->model = (*found).second;
        }
    }
}

void CWeaponFactory::DeleteWeaponGUISprites() {
    typedef PropertyMap::iterator Iterator;
    for (Iterator it = properties.begin(); it != properties.end(); ++it) {
        const char *name = (*it).second->iconName;
        if (name[0]) {
            for (Iterator other = properties.begin(); other != it; ++other) {
                if (!strcmp(name, (*other).second->iconName)) {
                    (*other).second->icon = 0;
                    break;
                }
            }
            CSprite *icon = (*it).second->icon;
            if (icon) {
                delete icon;
                (*it).second->icon = 0;
            }
        }
    }
}

void CWeaponFactory::DeleteWeaponParameters() {
    PropertyMap::iterator it = properties.begin();
    for (; it != properties.end(); ++it) {
        delete (*it).second;
        (*it).second = 0;
    }
}
