// AI-assisted GR8E69 reconstruction. See docs/research/player-lifecycle.md.
// Frontline reference by kyleckroeger and contributors (CC0).
#ifdef DECOMP_COMPARE
#include "PlayerMatrixInit.h"
#include "EAGLViewPort.h"
#include "GameSettings.h"

extern int g_bInMultiplayerMode;
extern CStaticObject *g_pStaticObjectMuzzleFlashNPC;

// Same owner test as the first-person weapon draw.
struct PlayerViewBinding {
    unsigned char unknown_0[0x18];
    int owner;
};
struct PlayerDrawContext {
    unsigned char unknown_0[0x114];
    PlayerViewBinding *binding;
};

static inline void DrawFlash(CPlayerObject &player, CDrawContext &context, CMatrix &flash,
                             CMatrix &world, const CMatrix &offset, float angle) {
    flash.BuildScale(player.mmgMuzzleScale);
    RotatePlayerView(flash, CVector3(0.0f, 1.0f, 0.0f), -angle);
    CMatrix::s_TempMat = flash;
    flash.Multiply(CMatrix::s_TempMat, offset);
    ((ISceneNode *)player.mountedGun)->GetTMLocalToWorld(world);
    CMatrix::s_TempMat = flash;
    flash.Multiply(CMatrix::s_TempMat, world);
    ((IMovingSceneNode *)g_pStaticObjectMuzzleFlashNPC)->SetTMLocalToWorld(flash);
    ((ISceneNode *)g_pStaticObjectMuzzleFlashNPC)->Draw(context);
}

void CPlayerObject::Draw(CDrawContext &context) {
    if (g_bInMultiplayerMode && ((PlayerDrawContext *)&context)->binding->owner == viewWord)
        viewProjection = *(CMatrix *)EAGL::ViewPort::gpViewProjectionMatrix;

    CWeapon *weapon = GetCurrentWeapon();
    CPlayerWeaponObject *held = GetCurrentPlayerWeapon();
    pathBits.noShells = 0;
    if (pathBits.bit27) {
        if (weapon && held) {
            if (!weapon->reloading || !weapon->reserveAmmo) {
                int state = 3;
                if (!g_cheats.unknown_8)
                    state = held->field_3ac;
                pathBits.noShells = state == 3;
            }
        } else if (pathBits.meleeImmune && weapon && (mountedGun->flags & 0x80000)) {
            pathBits.noShells = 1;
        }
    }

    if (!pathBits.meleeImmune || !mountedWeapon || !mountedWeapon->GetMuzzleFlashStatus()
        || !g_pStaticObjectMuzzleFlashNPC)
        return;

    float angle = mountedWeapon->field_35c;
    CMatrix flashStorage;
    CMatrix &flash = InitMatrix(flashStorage);
    CMatrix worldStorage;
    CMatrix &world = InitMatrix(worldStorage);
    if (!flags.bit18 || (mountedShotSide & 1))
        DrawFlash(*this, context, flash, world, mountedOffset, angle);
    if (flags.bit18 && (mountedShotSide & 2))
        DrawFlash(*this, context, flash, world, mountedOffsetAlt, angle + 3.14159274f);
    if (mountedWeapon) {
        int *particle = &mmgMuzzleParticle;
        for (int i = 0; i < field_fc4; ++i) {
            int id = *particle++;
            if (id)
                mountedWeapon->CreateMuzzlePuff(id, flash);
        }
        mountedWeapon->muzzlePuff = 0;
    }
}
#endif
