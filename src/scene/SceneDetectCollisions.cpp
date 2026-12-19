// AI-assisted partial reconstruction from GR8E69. See docs/SceneNode.md.
#if defined(DECOMP_COMPARE)
// Control flow informed by Medal of Honor: Frontline (CC0).
#include "SceneCollisions.h"
#include "Bullet.h"
#include "CDBObject.h"

static inline bool InvolvesBullet(const CScene::UNodePair &pair) {
    return pair.nodes.first->AsBullet() || pair.nodes.second->AsBullet();
}

struct BulletMatch {
    CBullet *bullet;
    BulletMatch(CBullet *b) : bullet(b) {}
    BulletMatch(const BulletMatch &other) : bullet(other.bullet) {}
    bool operator()(const CCollision &c) const { return bullet == c.first || bullet == c.second; }
};

typedef CScene::SCollisionIter Iter;
static inline Iter FindBullet(Iter first, Iter last, BulletMatch match) {
    Iter it = first;
    while (it != last) {
        if (match(*it.p))
            goto found;
        ++it;
    }
found:
    return it;
}

static inline Iter CopyCollisions(Iter first, Iter last, Iter out) {
    while (first != last) {
        *out.p = *first.p;
        ++out;
        ++first;
    }
    return out;
}

static inline bool Empty(const CScene::SCollisionVec &v) { return v.Size() == 0; }

// The returned iterator is the new end. This caller only uses the side effect.
static inline Iter Erase(CScene::SCollisionVec &collisions, Iter it) {
    it = CopyCollisions(it.p + 1, collisions.End(), it);
    it.p->~CCollision();
    collisions.count--;
    return it;
}

static inline int CollisionOrder(const CScene::UNodePair &pair) {
    if (pair.nodes.order <= 1)
        return 0;
    return (unsigned char)pair.nodes.order - 1;
}

int CScene::DetectFastCollisions(float dt) {
    collisions.Clear();
    SweepAllExtents();
    UNodePair *a = pairs0.begin();
    UNodePair *aEnd = pairs0.end();
    UNodePair *b = pairs1.begin();
    UNodePair *bEnd = pairs1.end();
    while (a != aEnd && b != bEnd) {
        if (*a == *b) {
            if (InvolvesBullet(*a)) {
                CCollision collision;
                collision.first = a->nodes.first;
                collision.second = a->nodes.second;
                collision.unknown_08 = dt;
                collision.unknown_10b = CollisionOrder(*a);
                switch (collision.Test()) {
                case 1:
                    break;
                case 2: {
                    CBullet *bullet = ((ISceneNode *)collision.first)->AsBullet();
                    if (!bullet)
                        bullet = ((ISceneNode *)collision.second)->AsBullet();
                    float limit = bullet->field_b4;
                    if (!(collision.depth >= limit)) {
                        bullet->field_b4 = collision.depth;
                        SCollisionIter it(0);
                        it = FindBullet(collisions.Begin(), collisions.End(), BulletMatch(bullet));
                        if (it != collisions.End())
                            Erase(collisions, it);
                        collisions.PushBack(collision);
                    }
                    break;
                }
                }
            }
            a++;
            b++;
        } else {
            // The original second comparison reads the possibly advanced first cursor.
            if (*b > *a)
                a++;
            if (*a > *b)
                b++;
        }
    }
    return !Empty(collisions);
}

int CScene::DetectSlowCollisions(float dt) {
    collisions.Clear();
    SweepAllExtents();
    int result = 0;
    UNodePair *a = pairs0.begin();
    UNodePair *aEnd = pairs0.end();
    UNodePair *b = pairs1.begin();
    UNodePair *bEnd = pairs1.end();
    while (a != aEnd && b != bEnd) {
        if (*a == *b) {
            if (!InvolvesBullet(*a)) {
                CCollision collision;
                collision.first = a->nodes.first;
                collision.second = a->nodes.second;
                collision.unknown_08 = dt;
                collision.unknown_10b = CollisionOrder(*a);
                bool passThru = false;
                if (((ISceneNode *)collision.first)->AsPlayerObject() || ((ISceneNode *)collision.first)->AsAnimObject() ||
                    ((ISceneNode *)collision.second)->AsPlayerObject() || ((ISceneNode *)collision.second)->AsAnimObject()) {
                    CCDBObject::DisablePassThru(true);
                    passThru = true;
                }
                int status = collision.Test();
                if (passThru)
                    CCDBObject::DisablePassThru(false);
                switch (status) {
                case 1:
                    break;
                case 2:
                    collisions.PushBack(collision);
                    result = 1;
                    break;
                }
            }
            a++;
            b++;
        } else {
            // The original second comparison reads the possibly advanced first cursor.
            if (*b > *a)
                a++;
            if (*a > *b)
                b++;
        }
    }
    return result;
}
#endif
