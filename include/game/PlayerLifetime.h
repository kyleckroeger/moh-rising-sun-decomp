// AI-assisted GR8E69 member views. See docs/research/player-lifecycle.md.
#ifndef GAME_PLAYER_LIFETIME_H
#define GAME_PLAYER_LIFETIME_H
#include "profile.h"
#include <map>
#include "CameraShake.h"
#include "Camera.h"
#include "../game-containers/TargetTypes.h"

typedef _STL::map<int, CPlayerWeaponObject *> PlayerWeaponMap;
extern "C" int DWI_free(void *);
extern const char playerTable[] __asm__("_vt.13CPlayerObject");
extern const char nodeTable[] __asm__("_vt.10ISceneNode");
extern CSprite *g_pMGCrossHair;

// Addresses here are offsets within one existing player allocation. The
// constructor and destructor touch members past the CameraShake.h prefix.
template <class T> static inline T &Member(void *storage, unsigned int offset) {
    return *(T *)((char *)storage + offset);
}

struct PlayerConstraintList {
    void *storage;
    int field_04, field_08, capacity, ownsStorage, field_14;
    void Initialize() {
        storage = 0;
        field_04 = field_08 = capacity = 0;
        field_14 = -1;
        ownsStorage = 1;
    }
    void Release() {
        if (ownsStorage && storage)
            DWI_free(storage);
    }
    void Bind(void *buffer, int size) {
        Release();
        storage = buffer;
        capacity = size;
        ownsStorage = 0;
    }
};

struct PlayerConstraints {
    CPlayerObject *owner;
    PlayerConstraintList first, second, third;
};

// As in PlayerTargetFind.cpp, with an additional vector after the count.
struct PlayerTargetSearch {
    WeakPtr<CPlayerObject, 8> owner;
    WeakPtr<ISceneNode, 8> chosen;
    TargetInfo targets[8];
    int count;
    unsigned char unknown_1b4[12];
    CVector3 field_1c0;
    int enabled;
    unsigned char changed;
    unsigned char unknown_1d5[10];
    unsigned char hudState;
};

typedef char PlayerTargetSizeCheck[sizeof(PlayerTargetSearch) == 0x1e0 ? 1 : -1];
typedef char PlayerWeaponMapSizeCheck[sizeof(PlayerWeaponMap) == 16 ? 1 : -1];
#endif
