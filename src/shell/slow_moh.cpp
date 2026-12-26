// slow_moh.cpp: the slow motion effect, which scales the frame time through a ramp in, a hold and a ramp out.
// AI-assisted GR8E69 reconstruction. See docs/research/frontend-profile-reset.md.
#include "profile.h"
#include <map>
#include "GameObjects.h"
#include "ScriptTimers.h"

template <class T> T MathFunClamp(T, T, T);

float g_slowMohRampIn = 10.0f;
float g_slowMohHold = 450.0f;
float g_slowMohRampOut = 10.0f;
float g_slowMohScalar = 0.1f;
float g_slowMohTimer = 0.0f;
float g_slowMohCrntScalar = 1.0f;
BSObject *g_pSlowMohBSObject = 0;

class ParticleTweaker {
  public:
    void SelectSystems(float);
};

void SlowMOH_Start(float rampIn, float hold, float rampOut, float scale, BSObject *owner) {
    rampIn = MathFunClamp(rampIn, 0.0f, 600.0f);
    hold = MathFunClamp(hold, 0.0f, 90000.0f);
    rampOut = MathFunClamp(rampOut, 0.0f, 600.0f);
    scale = MathFunClamp(scale, 0.001f, 1.0f);
    g_slowMohRampIn = rampIn;
    g_slowMohHold = hold;
    g_slowMohRampOut = rampOut;
    g_slowMohScalar = scale;
    g_slowMohTimer = rampIn + hold + rampOut;
    if (g_pSlowMohBSObject)
        BSObjectTriggerEvent(g_pSlowMohBSObject, 115, 0, g_pSlowMohBSObject, false);
    g_pSlowMohBSObject = owner;
}

void SlowMOH_Stop() {
    if (g_pSlowMohBSObject)
        BSObjectTriggerEvent(g_pSlowMohBSObject, 115, 0, g_pSlowMohBSObject, false);
    g_pSlowMohBSObject = 0;
    g_slowMohTimer = 0.0f;
    g_slowMohCrntScalar = 1.0f;
}

void SlowMOH_Update(float &delta) {
    if (!(g_slowMohTimer > 0.0f)) {
        g_slowMohTimer = 0.0f;
        g_slowMohCrntScalar = 1.0f;
        if (g_pSlowMohBSObject) {
            BSObjectTriggerEvent(g_pSlowMohBSObject, 115, 0, g_pSlowMohBSObject, false);
            g_pSlowMohBSObject = 0;
        }
    } else if (!(g_slowMohTimer >= g_slowMohRampOut)) {
        float t = g_slowMohTimer / g_slowMohRampOut;
        g_slowMohCrntScalar = (g_slowMohScalar - 1.0f) * t + 1.0f;
    } else if (!(g_slowMohTimer >= g_slowMohRampOut + g_slowMohHold)) {
        g_slowMohCrntScalar = g_slowMohScalar;
    } else {
        // GR8E69 uses the ramp-out duration as divisor on both edges.
        float t = (g_slowMohTimer - (g_slowMohRampOut + g_slowMohHold)) / g_slowMohRampOut;
        g_slowMohCrntScalar = (1.0f - g_slowMohScalar) * t + g_slowMohScalar;
    }
    if (!(g_slowMohTimer <= 0.0f))
        g_slowMohTimer -= delta;
    if (g_slowMohCrntScalar != 1.0f)
        delta *= g_slowMohCrntScalar;
}

// The object file marks place this empty method here, at the end of the file.
void ParticleTweaker::SelectSystems(float) {}
