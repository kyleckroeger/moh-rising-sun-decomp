// AI-assisted GR8E69 reconstruction. See docs/research/player-lifecycle.md.
// Frontline reference by kyleckroeger and contributors (CC0).
#include "PlayerMatrixInit.h"
#include "BasisRotation.h"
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

// Descriptive helper, as in the other player matrix code.
static inline void PostMultiply(CMatrix &a, const CMatrix &b) {
    CMatrix::s_TempMat = a;
    a.Multiply(CMatrix::s_TempMat, b);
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
    CMatrix flash;
    // The first flash works through the reference the inline initialization returns.
    CMatrix &firstFlash = InitMatrix(flash);
    CMatrix world;
    if (!CMatrix::s_ClassInit)
        CMatrix::InitClass();
    if (!flags.bit18 || (mountedShotSide & 1)) {
        firstFlash.BuildScale(mmgMuzzleScale);
        RotateRoll(firstFlash, angle);
        PostMultiply(firstFlash, mountedOffset);
        ((ISceneNode *)mountedGun)->GetTMLocalToWorld(world);
        PostMultiply(firstFlash, world);
        ((IMovingSceneNode *)g_pStaticObjectMuzzleFlashNPC)->SetTMLocalToWorld(firstFlash);
        ((ISceneNode *)g_pStaticObjectMuzzleFlashNPC)->Draw(context);
    }
    if (flags.bit18 && (mountedShotSide & 2)) {
        flash.BuildScale(mmgMuzzleScale);
        RotateRoll(flash, angle + 3.14159274f);
        PostMultiply(flash, mountedOffsetAlt);
        ((ISceneNode *)mountedGun)->GetTMLocalToWorld(world);
        PostMultiply(flash, world);
        ((IMovingSceneNode *)g_pStaticObjectMuzzleFlashNPC)->SetTMLocalToWorld(flash);
        ((ISceneNode *)g_pStaticObjectMuzzleFlashNPC)->Draw(context);
    }
    if (mountedWeapon) {
        for (int i = 0; i < field_fc4; ++i) {
            int id = (&mmgMuzzleParticle)[i];
            if (id)
                mountedWeapon->CreateMuzzlePuff(id, flash);
        }
        mountedWeapon->muzzlePuff = 0;
    }
}
