// AI-assisted GR8E69 reconstruction. See docs/research/player-lifecycle.md.
#include "StaticInitialization.h"
#include "CVector3.h"

extern float PHYS_RUNSPEED, PHYS_STRAFESPEED;
extern float WALK_TO_RUN_TRANSITION, STAND_TO_WALK_TRANSITION, PLAYERS_VELOCITY_SOUND_RATE;
extern CVector3 CAMERA_STAND_OFFSET, CAMERA_CROUCH_OFFSET, THIRD_PERSON_CAMERA_OFFSET, g_CameraOffset;

static inline void setOffset(CVector3 &v, float x, float y, float z) {
    v.Set(x, y, z);
    v.w = 1.0f;
}

static void initialize(int, int) GAME_FILE_INITIALIZER;
static void initialize(int start, int priority) {
    if (priority == 65535 && start) {
        PHYS_STRAFESPEED = PHYS_RUNSPEED;
        setOffset(CAMERA_STAND_OFFSET, 0.0f, 0.0f, 1.2f);
        setOffset(CAMERA_CROUCH_OFFSET, 0.0f, 0.0f, 0.1f);
        setOffset(THIRD_PERSON_CAMERA_OFFSET, 0.0f, -1.75f, 0.4f);
        setOffset(g_CameraOffset, 0.0f, 0.0f, 1.2f);
        WALK_TO_RUN_TRANSITION = PHYS_RUNSPEED * 0.8f;
        STAND_TO_WALK_TRANSITION = PHYS_RUNSPEED * 0.1f;
        PLAYERS_VELOCITY_SOUND_RATE = PHYS_RUNSPEED * 0.88f;
    }
}
