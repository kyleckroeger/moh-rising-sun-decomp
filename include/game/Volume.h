// AI-assisted scoped reconstruction from GR8E69; see docs/LightVolumes.md and
// docs/Collision.md.
#ifndef GAME_VOLUME_H
#define GAME_VOLUME_H
#pragma interface
#include "CVector3.h"
#include "DwiFactory.h"
#include "IVolume.h"

// 44 bytes as stored by AddContact, plus the link it fills at +44. The field
// names are descriptive; the separation is adjusted by CCollision's word at +20.
struct SClsnContact {
    CVector3 normal;
    CVector3 position;
    float separation;
    int feature;
    int subVolume;
    SClsnContact *next;
};

typedef dwi::CFactory<SClsnContact> SClsnContactPool;

// 36 bytes (CCSGVolume strides by 36). Field names are descriptive; the two words
// at +0 are what SwapOrder exchanges, and the contacts form a list through +44.
class ISceneNode;
class CCollision {
  public:
    CCollision();
    CCollision(const CCollision &);
    ~CCollision();
    static void *operator new(unsigned int, void *storage) { return storage; }
    CCollision &operator=(const CCollision &);
    CCollision &operator+=(const CCollision &);
    EClsnState Test();
    void SwapOrder();
    void AddContact(const SClsnContact &);
    void ClearContacts();
    void Reset(); // Not in the finished game: see collision.cpp.
    // Descriptive inline; the volume tests raise the result in this shape.
    void RaiseResult(int value) {
        if (value > result)
            result = value;
    }

    static SClsnContactPool ms_contactPool;

    ISceneNode *first;
    ISceneNode *second;
    float unknown_08;
    float depth;
    unsigned int lineTest : 1;
    unsigned int unknown_10a : 1;
    unsigned char unknown_10b : 2;
    unsigned int unknown_10c : 1;
    unsigned int unknown_10d : 1;
    unsigned int unknown_10e : 26;
    float separationOffset;
    int result;
    SClsnContact *contacts;
    int contactCount;
};

#endif
