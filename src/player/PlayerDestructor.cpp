// AI-assisted GR8E69 reconstruction. See docs/research/player-lifecycle.md.
// Frontline reference by kyleckroeger and contributors (CC0).
#ifdef DECOMP_COMPARE
#include "PlayerLifetime.h"

extern const char volumeTable[] __asm__("_vt.7IVolume");
extern const char shakeTable[] __asm__("_vt.Q213CPlayerObject12CCameraShake");
extern "C" void DestroyObserver(void *, int) __asm__("_._9IObserver");
extern "C" void DestroySubject(void *, int) __asm__("_._8ISubject");
extern "C" void DestroyHud(void *, int) __asm__("_._15CHeadsUpDisplay");
extern "C" void DestroyHearing(void *, int) __asm__("_._14CHearingVolume");
extern "C" void DestroyCapsule(void *, int) __asm__("_._11CVolCapsule");
extern "C" void DestroyDoodad(void *, int) __asm__("_._15CAIPlayerDoodad");

extern "C" void DestroyPlayer(CPlayerObject *, int) __asm__("_._13CPlayerObject");
void DestroyPlayer(CPlayerObject *player, int mode) {
    Member<const char *>(player, 0) = playerTable;
    CSprite *&overlay = player->flashSprite;
    if (overlay) {
        delete overlay;
        overlay = 0;
    }
    if (g_pMGCrossHair) {
        g_pMGCrossHair->~CSprite();
        g_pMGCrossHair = 0;
    }

    PlayerTargetSearch &finder = Member<PlayerTargetSearch>(player, 0x1d30);
    PlayerConstraints &constraints = *(PlayerConstraints *)player->constraints;
    TargetInfo *first = finder.targets;
    if (first) {
        TargetInfo *end = first + 8;
        while (end != first)
            DestroyObserver(&(--end)->field_00, 2);
    }
    DestroyObserver(&finder.chosen, 2);
    DestroyObserver(&finder.owner, 2);
    DestroyObserver(&player->lookAt, 2);
    DestroyObserver(&player->targetFind, 2);
    DestroyHud(&player->hud, 2);
    ((CCamera *)&player->clip)->CCamera::~CCamera();
    DestroySubject((char *)player + 0x10e0, 2);
    ((PlayerWeaponMap *)player->weaponMap)->~PlayerWeaponMap();
    Member<const char *>(&player->backgroundShake, 32) = shakeTable;
    Member<const char *>(&player->cameraShake, 32) = shakeTable;
    DestroyHearing((char *)player + 0xc60, 2);
    constraints.third.Release();
    constraints.second.Release();
    constraints.first.Release();
    DestroyCapsule(player->worldVolume, 2);
    DestroyCapsule(player->localVolume, 2);
    Member<const char *>(player, 0x130) = volumeTable;
    Member<const char *>(player, 0xe0) = volumeTable;
    DestroyDoodad(player->aiDoodad, 2);
    Member<const char *>(player, 0) = nodeTable;
    DestroyObserver(player, 0);
    if (mode & 1)
        CPlayerObject::operator delete(player);
}
#endif
