// AI-assisted reconstruction from GR8E69. See docs/research/frontline-player.md.
#include "PlayerFacing.h"
#include "MathFun.h"

extern float angVelZ;
extern float angVelX;
extern int g_bInMultiplayerMode;
extern "C" double fabs(double);
float MathFunRandomRealSigned(float, float);

void CPlayerObject::AttemptUpdateFacing(float dt) {
    angVelX = angularVelocityX;
    angVelZ = angularVelocityZ;
    if (!pathBits.meleeImmune) {
        lookAt.UpdatePlayer(localToWorld, yaw, pitch, dt);
        if (g_bInMultiplayerMode) {
            // Distinct from the controller at +0x1ca0 used for aim adjustment.
            TargetFind *finder = (TargetFind *)((char *)this + 0x1d30);
            finder->DetectTargets(localToWorld);
            finder->ChooseTarget();
            finder->ClearTargets();
        }
        ShakeCamera(field_284, field_288, dt);
        pitch += angularVelocityX * dt;
        yaw += angularVelocityZ * dt;
        if (!(yaw <= 3.141592741f))
            yaw -= 6.283185482f;
        else if (!(yaw >= -3.141592741f))
            yaw += 6.283185482f;

        float recovery = 0.0f;
        if (!(field_1130 >= 0.0f)) {
            if (!(pitch <= field_1134))
                field_1130 += pitch - field_1134;
            if (!(field_1130 >= 0.0f) && GetCurrentPlayerWeapon()) {
                recovery = GetCurrentPlayerWeapon()->recoilRecovery * (dt * 0.003f);
                if (!(-recovery >= field_1130)) {
                    recovery = -field_1130;
                    field_1130 = 0.0f;
                } else {
                    field_1130 += recovery;
                }
            } else {
                recovery = 0.0f;
                field_1130 = 0.0f;
            }
            pitch += recovery;
        }
        if (!cameraPitchUnhinged)
            pitch = MathFunClamp(pitch, -1.45f, 1.45f);
        float before = pitch;
        float kick = MathFunClamp(recoilPitch * dt, 0.0f, recoilPitch);
        pitch -= kick;
        if (!((float)fabs(recoilYaw) <= 0.0f)) {
            yaw += MathFunRandomRealSigned(-recoilYaw * 0.5f, recoilYaw * 0.5f);
            recoilYaw = 0.0f;
        }
        field_1138 = -kick;
        if (!cameraPitchUnhinged)
            pitch = MathFunClamp(pitch, -1.45f, 1.45f);
        if (!((float)fabs(recoilPitch) >= 0.001f))
            recoilPitch = 0.0f;
        field_1130 += pitch - before;
        field_1134 = pitch;
        recoilPitch -= kick;
        if (!(recoilPitch >= 0.0f))
            recoilPitch = 0.0f;
    }
    UpdateMovePath(dt);
    BuildPlayerView(*this);
}
