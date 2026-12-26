// AI-assisted reconstruction from GR8E69 motionblur.cpp. Function and variable names come from the symbol table; the
// state numbers' meanings are inferred from this code.
#include "MotionBlur.h"
#include "EAGLMaterial.h"
#include "EAGLRenderContext.h"

namespace MotionBlur {
static float gPrevAmount = 0.0f;
static float gCurrentAmount = 0.0f;
static float gTransitionTimer = 0.0f;
static float gDeltaAmount = 0.0f;
static float gAmount = 0.0f;
static float gRampIn = 0.0f;
static float gRampOut = 0.0f;
static float gDuration = 0.0f;
static int gState = 0;
static int gPaused = 0;
}

void MotionBlur::SetFrameBlur(float amount, float rampIn, float rampOut, float duration) {
    gAmount = amount;
    gRampIn = rampIn;
    gRampOut = rampOut;
    gDuration = duration;
    gCurrentAmount = 0.0f;
    gState = 1;
    gTransitionTimer = rampIn;
    if (rampIn == 0.0f)
        gDeltaAmount = amount;
    else
        gDeltaAmount = amount / rampIn;
    if (gDuration == 0.0f && gRampOut == 0.0f) {
        if (gAmount == gCurrentAmount) {
            gState = 0;
            gTransitionTimer = 0.0f;
            gDeltaAmount = 0.0f;
        } else {
            gDeltaAmount = (gAmount - gCurrentAmount) / gRampIn;
        }
    }
}

void MotionBlur::StopFrameBlur() {
    gState = 0;
    gCurrentAmount = 0.0f;
}

void MotionBlur::Update(float dt) {
    gPaused = 0;
    if (!(gCurrentAmount <= 0.95f))
        gCurrentAmount = 0.95f;
    if (!(gCurrentAmount >= 0.0f))
        gCurrentAmount = 0.0f;
    gPrevAmount = gCurrentAmount;
    EAGL::Device::Get()->GetCurrentRenderContext()->extensionData.EnableMotionBlur(gCurrentAmount, true);
    switch (gState) {
    case 0:
        break;
    case 1:
        gCurrentAmount = gDeltaAmount * dt + gCurrentAmount;
        if (!(gCurrentAmount <= gAmount)) {
            gCurrentAmount = gAmount;
            gState = 2;
            gTransitionTimer = gDuration;
            gDeltaAmount = 0.0f;
            if (gDuration == 0.0f && gRampOut == 0.0f)
                gState = 0;
        }
        break;
    case 2:
        gTransitionTimer -= dt;
        if (!(gTransitionTimer > 0.0f)) {
            gState = 3;
            gTransitionTimer = gRampOut;
            if (gRampOut == 0.0f)
                gDeltaAmount = -gAmount;
            else
                gDeltaAmount = -gAmount / gRampOut;
        }
        break;
    case 3:
        gCurrentAmount = gDeltaAmount * dt + gCurrentAmount;
        if (!(gCurrentAmount >= 0.0f))
            gState = 0;
        break;
    }
}

// Stand-in: the linker removed an unused function between Update and Pause. Only its constant is left in .rodata, so its
// name and purpose are unknown.
static float RemovedFunction() { return 0.0f; }

void MotionBlur::Pause() {
    gPaused = 1;
    EAGL::RenderContext *context = EAGL::Device::Get()->GetCurrentRenderContext();
    if (context)
        context->extensionData.EnableMotionBlur(0.0f, true);
}
