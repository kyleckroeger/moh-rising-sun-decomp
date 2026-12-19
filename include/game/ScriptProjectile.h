#ifndef GAME_SCRIPT_PROJECTILE_H
#define GAME_SCRIPT_PROJECTILE_H

// AI-assisted reconstruction from GR8E69. See docs/Script.md.
// Only the factory methods called by these handlers are declared.
#include "Weapon.h"

class CWeaponFactory {
  public:
    WeaponProperties_struct *GetWeaponPropertiesByCRC(int, int *);
};

class CBulletFactory {
  public:
    CBullet *CreateBullet(int, bool, const CVector3 &, const CVector3 &, float, EClsnId, float, ISceneNode *);
};

extern CBulletFactory *g_pBulletFactory;
extern CWeaponFactory *g_pWeaponFactory;

void AdjustAim(CVector3 &, float);
typedef CAttachableObject::AttachMesh AttachMesh;

// GR8E69 assumes a requested attachment exists. On a miss this returns
// the end pointer, which the caller still uses for a matrix read.
static inline AttachMesh::Node *FindAttachment(AttachMesh *mesh, int attachment) {
    AttachMesh::Node *node = mesh->nodes;
    int n = mesh->nodeCount;
    int i = 0;
    if (n > 0) {
        while (node->id != attachment) {
            ++i;
            ++node;
            if (i >= n)
                return node;
        }
    }
    return node;
}

static inline void ReadWeapon(char *name, int &bullet, float &speed, bool &projectile) {
    int crc = AssetCRC(name);
    int index = 0;
    WeaponProperties_struct *props = g_pWeaponFactory->GetWeaponPropertiesByCRC(crc, &index);
    if (props) {
        bullet = props->bulletIndex;
        speed = props->bulletSpeedScale;
        if (!props->projectile)
            projectile = false;
    }
}

#endif
