// AI-assisted reconstruction from GR8E69 bulletfactory.cpp; see docs/Bullets.md,
// docs/research/frontline-gameplay.md and docs/research/frontline-mid.md.
#include "profile.h"
#include <map>
#include "BulletFactory.h"
#include "Sphere.h"
#include "GameObjects.h"
#include "ParameterFile.h"
#include "Sprite.h"
#include "Weapon.h"
#include <string.h>

// The pool behind each kind of bullet.
template <class T, class P, class E>
CBulletFactoryHelper<T, P, E>::CBulletFactoryHelper() {
    properties = 0;
    first = 0;
    initialized = 0;
}

template <class T, class P, class E> void CBulletFactoryHelper<T, P, E>::Init(P *table) {
    properties = table;
    first = 0;
    factory.Init(sizeof(T), 64, 0.0f);
    initialized = 1;
}

template <class T, class P, class E> void CBulletFactoryHelper<T, P, E>::Reset() {
    first = 0;
    factory.Reset();
}

template <class T, class P, class E> void CBulletFactoryHelper<T, P, E>::Shutdown() {
    first = 0;
    factory.Shutdown();
    initialized = 0;
}

template <class T, class P, class E>
T *CBulletFactoryHelper<T, P, E>::CreateBullet(E type, const CVector3 &position, const CVector3 &direction, float speed,
                                               EClsnId id, float damage, ISceneNode *owner) {
    T *bullet;
    if (!factory.AllocateGameObject(bullet))
        return 0;
    bullet->Init(type, &properties[type], position, direction, speed, id, damage, owner, false);
    bullet->nextBullet = first;
    first = bullet;
    return bullet;
}

template <class T, class P, class E> void CBulletFactoryHelper<T, P, E>::DestroyBullet(T *bullet) {
    T **link = &first;
    T *node = first;
    while (node != bullet) {
        link = &node->nextBullet;
        node = node->nextBullet;
    }
    *link = bullet->nextBullet;
    bullet->Shutdown();
    bullet->IGO_Destroy();
}

CBulletFactory::CBulletFactory() {
    initialized = 0;
    projectileProperties = 0;
    thrownProperties = 0;
}
void CBulletFactory::Init() {
    LoadBulletParameters();
    LoadBulletGUISprites();
    projectiles.Init(projectileProperties);
    mountedProjectiles.Init(projectileProperties);
    thrown.Init(thrownProperties);
    initialized = 1;
}
void CBulletFactory::Reset() {
    projectiles.Reset();
    mountedProjectiles.Reset();
    thrown.Reset();
}
void CBulletFactory::Shutdown() {
    DeleteBulletGUISprites();
    projectiles.Shutdown();
    mountedProjectiles.Shutdown();
    thrown.Shutdown();
    delete[] thrownProperties;
    delete[] projectileProperties;
    thrownProperties = 0;
    projectileProperties = 0;
    initialized = 0;
}
CBullet *CBulletFactory::CreateBullet(int type, bool projectile, const CVector3 &position, const CVector3 &direction, float speed, EClsnId id, float scale, ISceneNode *owner) {
    if (projectile) {
        if (id == 3) return mountedProjectiles.CreateBullet((EProjectileBulletTypes)type, position, direction, speed, (EClsnId)3, scale, owner);
        return projectiles.CreateBullet((EProjectileBulletTypes)type, position, direction, speed, id, scale, owner);
    }
    return thrown.CreateBullet((EThrownBulletTypes)type, position, direction, speed, id, scale, owner);
}
void CBulletFactory::DestroyBullet(CBullet *bullet) {
    if (bullet->bulletKind == 1) {
        if (bullet->GetCollisionId() == 3) mountedProjectiles.DestroyBullet((CProjectileBullet *)bullet);
        else projectiles.DestroyBullet((CProjectileBullet *)bullet);
    } else {
        thrown.DestroyBullet((CThrownBullet *)bullet);
    }
}
int CBulletFactory::GetBulletByCRC(unsigned int crc) {
    int i;
    ProjectileBulletProperties_struct *p = projectiles.properties;
    for (i = 0; i < 36; p++, i++)
        if (p->crc == crc) return i;
    ThrownBulletProperties_struct *t = thrown.properties;
    for (i = 0; i < 12; t++, i++)
        if (t->crc == crc) return i;
    return -1;
}
void *CBulletFactory::GetBulletSprite(bool projectile, int index) {
    if (projectile) return projectileProperties[index].sprite;
    return thrownProperties[index].sprite;
}

static void _ConvertShapeNamePostfixForPlatform(char *name) {
    static char kPeriod = '.';
    char *extension = strrchr(name, kPeriod);
    if (extension)
        strncpy(extension, ".gsh", 4);
}

void CBulletFactory::LoadBulletParameters() {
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
    int projectiles, thrown;
    memcpy(&projectiles, file + 4, 4);
    memcpy(&thrown, file + 8, 4);
    projectileProperties = (ProjectileBulletProperties_struct *)DWI_alloc(
        "source/weapons/bulletfactory.cpp:465", projectiles * sizeof(*projectileProperties), 1024);
    thrownProperties = (ThrownBulletProperties_struct *)DWI_alloc(
        "source/weapons/bulletfactory.cpp:466", thrown * sizeof(*thrownProperties), 1024);

    short offset = 12;
    for (int read = 0; read < thrown + projectiles;) {
        short type;
        memcpy(&type, file + offset, 2);
        offset += 2;
        switch (type) {
        case 1:
            offset += 2;
            _ConvertShapeNamePostfixForPlatform(((WeaponProperties_struct *)(file + offset))->iconName);
            offset += sizeof(WeaponProperties_struct);
            break;
        case 2: {
            short index;
            memcpy(&index, file + offset, 2);
            offset += 2;
            ProjectileBulletProperties_struct *record = (ProjectileBulletProperties_struct *)(file + offset);
            _ConvertShapeNamePostfixForPlatform(record->name);
            memcpy(&projectileProperties[index], record, sizeof(*record));
            offset += sizeof(*record);
            read++;
            break;
        }
        case 3: {
            short index;
            memcpy(&index, file + offset, 2);
            offset += 2;
            ThrownBulletProperties_struct *record = (ThrownBulletProperties_struct *)(file + offset);
            _ConvertShapeNamePostfixForPlatform(record->name);
            memcpy(&thrownProperties[index], record, sizeof(*record));
            offset += sizeof(*record);
            read++;
            break;
        }
        }
    }
    TLT_CloseFile(file);
}

void CBulletFactory::LoadBulletGUISprites() {
    int i;
    for (i = 0; i < 36; i++) {
        projectileProperties[i].sprite = 0;
        const char *name = projectileProperties[i].name;
        if (name[0]) {
            for (int j = 0; j < i; j++) {
                if (!strcmp(name, projectileProperties[j].name)) {
                    projectileProperties[i].sprite = projectileProperties[j].sprite;
                    break;
                }
            }
            if (!projectileProperties[i].sprite) {
                projectileProperties[i].sprite = new ("source/weapons/bulletfactory.cpp:567") CSprite(name, CSprite::SpriteLoadUnknown1);
                CSprite *sprite = (CSprite *)projectileProperties[i].sprite;
                if (!sprite->file) {
                    delete sprite;
                    projectileProperties[i].sprite = 0;
                }
            }
        }
    }
    for (i = 0; i < 12; i++) {
        thrownProperties[i].sprite = 0;
        const char *name = thrownProperties[i].name;
        if (name[0]) {
            for (int j = 0; j < i; j++) {
                if (!strcmp(name, thrownProperties[j].name)) {
                    thrownProperties[i].sprite = thrownProperties[j].sprite;
                    break;
                }
            }
            if (!thrownProperties[i].sprite) thrownProperties[i].sprite = new ("source/weapons/bulletfactory.cpp:603") CSprite(name, CSprite::SpriteLoadUnknown1);
        }
    }
}

void CBulletFactory::DeleteBulletGUISprites() {
    int i;
    int j;
    for (i = 0; i < 36; i++) {
        const char *name = projectileProperties[i].name;
        if (name[0]) {
            for (j = 0; j < i; j++) {
                if (strcmp(name, projectileProperties[j].name) == 0) {
                    projectileProperties[i].sprite = 0;
                    break;
                }
            }
            if (projectileProperties[i].sprite) {
                delete (CSprite *)projectileProperties[i].sprite;
                projectileProperties[i].sprite = 0;
            }
        }
    }
    for (i = 0; i < 12; i++) {
        const char *name = thrownProperties[i].name;
        if (name[0]) {
            for (j = 0; j < i; j++) {
                if (strcmp(name, thrownProperties[j].name) == 0) {
                    thrownProperties[i].sprite = 0;
                    break;
                }
            }
            if (thrownProperties[i].sprite) {
                delete (CSprite *)thrownProperties[i].sprite;
                thrownProperties[i].sprite = 0;
            }
        }
    }
}

float CBulletFactory::GetBulletWeight(bool projectile, int index) {
    if (projectile) return projectileProperties[index].weight;
    return thrownProperties[index].weight;
}
