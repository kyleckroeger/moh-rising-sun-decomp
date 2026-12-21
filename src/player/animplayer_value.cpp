// AI-assisted GR8E69 reconstruction. See docs/PlayerObject.md.
#include "CameraShake.h"
#include <string.h>
#include "MathFun.h"
extern "C" int strcasecmp(const char *, const char *);
static inline float Wrap(float angle) {
    if (!(angle <= 3.14159265f)) {
        angle -= 6.2831853f;
    } else if (!(angle >= -3.14159265f)) {
        angle += 6.2831853f;
    }
    return angle;
}
float CAnimatedPlayer::GetValue(const char *name) {
    if (!strcmp(name, "MoveType")) {
        float rate;
        int count;
        GetFlocoParams(rate, count);
        return count;
    }
    if (!strcasecmp(name, "PostureType")) {
        return player->pathFlags & 0x400000 ? 0.0f : 1.0f;
    }
    if (!strcmp(name, "WeaponType")) {
        int type = 0;
        if (player->GetCurrentWeapon()) {
            type = player->GetCurrentWeapon()->properties->weaponType;
        }
        return type == 1 ? 0.0f : 1.0f;
    }
    if (!strcasecmp(name, "TurnDir")) {
        float angle = Wrap(player->GetHeading());
        float heading = Wrap(flocoHeading);
        return angle > heading ? 0.0f : 1.0f;
    }
    if (!strcasecmp(name, "Pitch")) {
        return MathFunClamp(-player->pitch, -0.785398f, 0.785398f) * 1.27323985f;
    }
    if (!strcasecmp(name, "Yaw")) {
        return MathFunClamp(-player->GetHeading(), -0.785398f, 0.785398f) * 1.27323985f;
    }
    return 0.0f;
}
