// AI-assisted reconstruction from GR8E69, with Medal of Honor: Frontline as a semantic reference.
// Part of the original bulletfactory.cpp: the instantiations of its helper template, which the linker placed in the
// shared template section. Each pooled bullet's IGameObject base is at +0x38.
#include "BulletFactory.h"

// The pooled objects' full sizes. The bullet views stop short of the objects' ends.
inline int PooledSize(CProjectileBullet *) { return 448; }
inline int PooledSize(CThrownBullet *) { return 640; }

template <class T, class P, class E>
CBulletFactoryHelper<T, P, E>::CBulletFactoryHelper() {
    properties = 0;
    first = 0;
    initialized = 0;
}

template <class T, class P, class E> void CBulletFactoryHelper<T, P, E>::Init(P *table) {
    properties = table;
    first = 0;
    factory.Init(PooledSize((T *)0), 64, 0.0f);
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
    ((IGameObject *)((char *)bullet + T::EntryOffset))->IGO_Destroy();
}

template ProjectileHelper::CBulletFactoryHelper();
template ThrownHelper::CBulletFactoryHelper();
template void ProjectileHelper::Init(ProjectileBulletProperties_struct *);
template void ThrownHelper::Init(ThrownBulletProperties_struct *);
template void ProjectileHelper::Reset();
template void ThrownHelper::Reset();
template void ProjectileHelper::Shutdown();
template void ThrownHelper::Shutdown();
template CProjectileBullet *ProjectileHelper::CreateBullet(EProjectileBulletTypes, const CVector3 &, const CVector3 &, float, EClsnId, float, ISceneNode *);
template CThrownBullet *ThrownHelper::CreateBullet(EThrownBulletTypes, const CVector3 &, const CVector3 &, float, EClsnId, float, ISceneNode *);
template void ProjectileHelper::DestroyBullet(CProjectileBullet *);
template void ThrownHelper::DestroyBullet(CThrownBullet *);
