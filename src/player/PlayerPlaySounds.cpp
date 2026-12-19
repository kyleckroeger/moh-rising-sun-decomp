// Adapted from kyleckroeger/moh-frontline-decomp (CC0). See docs/research/frontline-player.md.
#ifdef DECOMP_COMPARE
#include "SoundPlaybackInit.h"
#include "Moh3SoundEvents.h"
#include "CameraShake.h"

extern int g_bInMultiplayerMode;
extern int g_bCoopMultiplayer;
extern float PLAYERS_VELOCITY_SOUND_RATE;
extern float PHYS_RUNSPEED;
extern float MP_SPEED_SCALE;
extern "C" float sqrtf(float);
void MakeNoise(ISceneNode *, int, float, int);

// Same defaults as SoundPlayback.cpp.
inline Moh3SoundEvent::Moh3SoundEvent() : field_24(0), field_28(0.0f), field_2c(1),
    field_30(0), volume(1.0f), field_38(1) {}
inline OpCodesSoundEvent::OpCodesSoundEvent() {}

static inline void StepEvent(int code, const CPlayerObject *player) {
    if (!g_bCoopMultiplayer) {
        OpCodesSoundEvent instance;
        OpCodesSoundEvent &event = instance;
        event.field_30 = code;
        event.field_2c = (short)player->surfaceSound;
        event.field_38 = 1;
        event.field_24 = 0;
        event.field_28 = 0.0f;
        event.SendEvent();
    }
}

void CPlayerObject::PlaySounds(bool moving, bool start, float landSpeed, float dt) {
    if (!surfaceSound)
        surfaceSound = 40;
    if (start) {
        OpCodesSoundEvent event;
        event.field_2c = (short)surfaceSound;
        event.field_38 = 1;
        event.field_28 = 0.0f;
        event.field_30 = 0;
        event.field_24 = 0;
        event.SendEvent();
    }
    if (!(landSpeed <= 0.25f)) {
        if (!(landSpeed <= 4.0f)) {
            field_10c2 = 10;
            OpCodesSoundEvent event;
            event.field_30 = 18;
            event.field_2c = (short)surfaceSound;
            event.field_24 = 0;
            event.field_28 = 0.0f;
            event.field_38 = 1;
            event.SendEvent();
            event.SendEvent();
            event.field_30 = 9;
            event.SendEvent();
            event.field_30 = 20;
            event.SendEvent();
        } else {
            field_10c2 = 1;
        }
        MakeNoise((ISceneNode *)this, 48, 0.5f, 1);
    }
    if (field_10c2) {
        field_10c2 -= (int)(dt + 0.5f);
        if (field_10c2 <= 0) {
            OpCodesSoundEvent event;
            event.field_24 = 0;
            event.field_2c = (short)surfaceSound;
            event.field_38 = 1;
            event.field_28 = 0.0f;
            event.field_30 = 9;
            event.SendEvent();
            event.field_30 = 20;
            event.SendEvent();
            field_10c2 = 0;
        }
    }

    if (g_bInMultiplayerMode)
        return;
    CVector3 horizontal(velocity.x, velocity.y, 0.0f);
    float speed = horizontal.LengthSquaredXY();
    if (pathBits.bit19 || !(speed >= 0.00001f)) {
        if (!(field_d50 <= 0.0f) && (moving || pathBits.climbing)) {
            StepEvent(4, this);
            MakeNoise((ISceneNode *)this, 48, 0.0f, 1);
        }
        flags.flag27 = 1;
        field_d50 = 0.0f;
    } else {
        float scale = sqrtf(speed) / PLAYERS_VELOCITY_SOUND_RATE;
        if (!(scale <= 1.0f))
            scale = 1.0f;
        else if (!(scale >= 0.0f))
            scale = 0.0f;
        if (!(field_d50 <= 0.0f)) {
            field_d50 -= dt * 0.016683351f;
            if (field_d50 > 0.0f)
                return;
        }
        if (flags.flag27 || pathBits.climbing)
            field_d50 = 0.37f;
        else
            field_d50 = 1.32f - scale;
        if (moving || pathBits.climbing) {
            int code = (int)(4.0f * scale + 4.5f);
            float noise = speed + speed;
            StepEvent(code, this);
            flags.flag27 = 0;
            float run = PHYS_RUNSPEED * PHYS_RUNSPEED;
            if (g_bInMultiplayerMode)
                run = run * MP_SPEED_SCALE * MP_SPEED_SCALE;
            MakeNoise((ISceneNode *)this, 48, noise / run, 1);
        }
    }
}
#endif
