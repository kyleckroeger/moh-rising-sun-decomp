// AI-assisted GR8E69 reconstruction. See docs/research/player-lifecycle.md.
// Frontline reference by kyleckroeger and contributors (CC0).
#ifdef DECOMP_COMPARE
#include "PlayerLifetime.h"

extern const char observerTable[] __asm__("_vt.9IObserver");
extern const char cameraTable[] __asm__("_vt.7CCamera");
extern const char basicTable[] __asm__("_vt.10BSGO_Basic");
extern const char scriptPlayerTable[] __asm__("_vt.11BSGO_Player");
extern const char boxTable[] __asm__("_vt.7CVolBox");
extern const char capsuleTable[] __asm__("_vt.11CVolCapsule");
extern "C" void ConstructDoodad(void *) __asm__("__15CAIPlayerDoodad");
extern "C" void ConstructHearing(void *) __asm__("__14CHearingVolume");
extern "C" void ConstructHud(void *) __asm__("__15CHeadsUpDisplay");

static inline void InitNode(void *storage) {
    Member<const char *>(storage, 0) = observerTable;
    Member<int>(storage, 4) = 0;
    Member<ObserverLinkBase>(storage, 8).next = 0;
    Member<ObserverLinkBase>(storage, 8).prev = 0;
    Member<void *>(storage, 16) = storage;
    Member<int>(storage, 0x14) = 0;
    Member<int>(storage, 0x18) = 0;
    Member<int>(storage, 0x1c) = 0;
    Member<int>(storage, 0x20) = 0;
    Member<int>(storage, 0x24) = 0;
    Member<int>(storage, 0x28) = 0;
    Member<int>(storage, 0x2c) = 0;
    Member<int>(storage, 0x30) = 0;
    Member<int>(storage, 0x34) = 0;
    Member<const char *>(storage, 0) = nodeTable;
}

static inline void InitMatrix() {
    if (!CMatrix::s_ClassInit)
        CMatrix::InitClass();
}

static inline void InitCamera(CCamera &camera) {
    InitNode(&camera);
    Member<const char *>(&camera, 0) = cameraTable;
    camera.nearClip = 0.001f;
    camera.farClip = 1000.0f;
    camera.projectionX = camera.projectionY = 0.5f;
    InitMatrix();
    camera.localToWorld.GetSlot(0);
    InitMatrix();
    camera.worldToCamera.GetSlot(0);
    InitMatrix();
    InitMatrix();
    camera.worldToCameraValid = 1;
    camera.cameraToClipValid = 0;
    camera.worldToClipValid = 0;
    camera.field_160 = 1;
    CPlane *planes = camera.frustum.planes;
    for (int i = 0; i < 10; ++i)
        planes[i].normal.w = 1.0f;
    camera.script = 0;
}

static inline void InitBox(void *box) {
    Member<const char *>(box, 0) = boxTable;
    Member<CVector3>(box, 0x10).w = 1.0f;
    Member<CVector3>(box, 0x20).w = 1.0f;
    Member<CVector3>(box, 0x30).w = 1.0f;
    Member<CVector3>(box, 0x40).w = 1.0f;
}

static inline void InitCapsule(void *capsule) {
    Member<const char *>(capsule, 0) = capsuleTable;
    Member<CVector3>(capsule, 0x10).w = 1.0f;
    Member<CVector3>(capsule, 0x20).w = 1.0f;
    Member<CVector3>(capsule, 0x30).w = 1.0f;
}

static inline void InitSearch(PlayerTargetSearch &finder) {
    new (&finder.owner) WeakPtr<CPlayerObject, 8>;
    finder.owner.Assign(0);
    new (&finder.chosen) WeakPtr<ISceneNode, 8>((ISceneNode *)0);
    for (int i = 0; i < 8; ++i) {
        new (&finder.targets[i].field_00) WeakPtr<ISceneNode, 8>;
        finder.targets[i].field_20.w = 1.0f;
    }
    finder.count = 0;
    finder.field_1c0.w = 1.0f;
    finder.enabled = 0;
    finder.hudState = 0;
    for (int i = 0; i < 8; ++i) {
        finder.targets[i].field_00.Assign(0);
        finder.targets[i].field_1c = 9999.0f;
        finder.targets[i].field_18 = 0;
    }
    finder.changed = 0;
}

extern "C" CPlayerObject *ConstructPlayer(CPlayerObject *) __asm__("__13CPlayerObject");
CPlayerObject *ConstructPlayer(CPlayerObject *player) {
    InitNode(player);
    Member<const char *>(player, 0) = playerTable;
    ConstructDoodad(player->aiDoodad);
    InitMatrix();
    InitMatrix();
    InitBox(player->boxStorage);
    InitBox(player->boxStorage + 0x50);
    InitCapsule(player->localVolume);
    InitCapsule((char *)player + 0x1d0);
    player->velocity.w = 1.0f;
    player->acceleration.w = 1.0f;
    player->force.w = 1.0f;
    player->position.w = 1.0f;

    PlayerConstraints &lists = *(PlayerConstraints *)player->constraints;
    lists.owner = player;
    lists.first.Initialize();
    lists.second.Initialize();
    lists.third.Initialize();
    lists.first.Bind(player->constraints + 0x50, 128);
    lists.second.Bind(player->constraints + 0x850, 16);
    lists.third.Bind(player->constraints + 0x950, 16);
    ConstructHearing((char *)player + 0xc60);
    new (&player->cameraShake) CPlayerObject::CCameraShake;
    new (&player->backgroundShake) CPlayerObject::CCameraShake;
    player->cameraOffset.w = 1.0f;
    Member<CVector3>(player, 0xdd0).w = 1.0f;
    player->peekBase.w = 1.0f;
    player->peekRight.w = 1.0f;
    player->flashSprite = 0;
    new (player->weaponMap) PlayerWeaponMap;
    InitMatrix();
    InitMatrix();
    InitMatrix();
    InitMatrix();
    player->mmgMuzzleScale.w = 1.0f;
    player->mmgDirection.w = 1.0f;
    player->mountedCrosshair = 0;
    InitMatrix();
    InitMatrix();
    player->field_10a0.w = 1.0f;

    void *script = (char *)player + 0x10e0;
    Member<const char *>(script, 0) = basicTable;
    Member<int>(script, 4) = 0;
    Member<int>(script, 8) = 0;
    Member<int>(script, 12) = 0;
    Member<int>(script, 16) = 0;
    Member<const char *>(script, 0) = scriptPlayerTable;
    Member<int>(script, 0x38) = 0;

    InitCamera(*(CCamera *)&player->clip);
    ConstructHud(&player->hud);
    CPlayerObject::AimAdjust &aim = *(CPlayerObject::AimAdjust *)&player->targetFind;
    new (&aim) WeakPtr<ISceneNode, 8>((ISceneNode *)0);
    aim.target.w = 1.0f;
    aim.lastTarget.w = 1.0f;
    aim.active = aim.field_40 = 0;
    new (&player->lookAt) WeakPtr<ISceneNode, 8>((ISceneNode *)0);
    player->lookAt.target.w = 1.0f;
    player->lookAt.active = 0;
    InitSearch(Member<PlayerTargetSearch>(player, 0x1d30));
    player->field_d48 = 0;
    player->flags.mmgFreeDown = 0;
    player->flags.mmgRotateWithMech = 0;
    player->thrownWeapon = 0;
    player->mmgBase = 0;
    player->lookatTrigger = 0;
    player->lookatAngle = 0.0f;
    player->lookatValue = 0.0f;
    return player;
}
#endif
