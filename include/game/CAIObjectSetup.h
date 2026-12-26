// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
// CAIObject's inline members that set an object up from its script, and its choice of a grenade throw. They are inlined
// into AIFilter.cpp and bsbifunc.cpp. AIObject.cpp emitted a copy of each, after its other inline members, and the linker
// removed them: their constants are the end of its pool, in this order. The names and this header are inferred.
#ifndef GAME_CAIOBJECT_SETUP_H
#define GAME_CAIOBJECT_SETUP_H
#include "CAIObject.h"

inline CAITargeting &CAIObject::GetTargeting() { return targeting; }

// Tenths of a second; zero means one tenth.
inline void CAIObject::SetReactionDelay(unsigned char tenths) {
    if (tenths == 0)
        parameters.reactionDelay = 0.1f;
    else
        parameters.reactionDelay = (unsigned int)tenths * 0.1f;
}

inline void CAIObject::SetTrackingDelay(unsigned char level) {
    switch (level) {
    case 0:
        parameters.trackingDelay = 0.2f;
        break;
    case 1:
        parameters.trackingDelay = 0.66f;
        break;
    case 2:
        parameters.trackingDelay = 0.99f;
        break;
    }
}

// Selects blind fire and the two accuracy angles/ranges for a script level.
inline void CAIObject::SetAccuracy(int level) {
    GetTargeting().blindFireMode = level;
    switch (level) {
    case 0:
        parameters.accuracyNear = 3.0f * 0.017453294f;
        parameters.accuracyFar = 2.5f;
        break;
    case 1:
        parameters.accuracyNear = 2.0f * 0.017453294f;
        parameters.accuracyFar = 1.8f;
        break;
    case 2:
        parameters.accuracyNear = 0.017453294f;
        parameters.accuracyFar = 0.666f;
        break;
    }
}

// Tries the throws that the bits of `throws` allow, by angle. Returns the bit of the first that works, or 0.
inline int CAIObject::ChooseGrenadeShot(int throws, float &shot) {
    if (targeting.HasValidTarget()) {
        if ((throws & 1) && (shot = targeting.TestGrenadeShot(0.3490659f)) != -1.0f)
            return 1;
        if ((throws & 2) && (shot = targeting.TestGrenadeShot(0.78539824f)) != -1.0f)
            return 2;
        if ((throws & 4) && (shot = targeting.TestGrenadeShot(0.087266475f)) != -1.0f)
            return 4;
    }
    return 0;
}

// Stand-in. Proven: AIObject.cpp's pool ends with one more 1.0f. Returning a vector needs exactly that. Guessed: the rest.
inline CVector3 CAIObject::GetUnknownVector() const { return physics.position; }

#endif
