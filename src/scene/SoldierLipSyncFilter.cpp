// AI-assisted reconstruction from GR8E69. See docs/SceneObjects.md.
#include "SceneObjects.h"
#include "../game-containers/TargetTypes.h"

extern WeakPtr<CSoldierObject, 8> g_lipSyncSoldier[32];
float g_MaxLipSyncSample = 0.0f;
float g_MaxLipSyncAvg = 0.0f;

// The input callback uses the channel byte at filter offset +0x1a.
struct LipSyncInput {
    int (*update)(LipSyncInput *, int, void *, void *, int);
};

struct LipSyncFilterState {
    unsigned char unknown_0[8];
    LipSyncInput *input;
    unsigned char unknown_0c[0x1a - 0xc];
    unsigned char channel;
    unsigned int slot;
};

int CSoldierObject::LipSyncFilterUpdate(void *filter, int count, void *arg, void *buffer, int) {
    static unsigned int samplesPerUpdate = 2940;
    static float blendScaleFactor = 1.5f;
    LipSyncFilterState *state = (LipSyncFilterState *)filter;
    if (!state || state->slot > 31)
        return count;
    CSoldierObject *soldier = (CSoldierObject *)g_lipSyncSoldier[state->slot].GetSubject();
    if (!soldier)
        return count;
    if (state->input) {
        int result = state->input->update(state->input, count, arg, buffer, state->channel);
        if (result <= 0) {
            soldier->SetLipsynchBlendWeight(0.0f);
            return result;
        }
    }
    const float scale = (1.0f / 32768.0f);
    soldier->lipSyncSamples += count;
    for (int i = 0; i < count; i++) {
        float sample = ((float *)buffer)[i];
        if (!(sample >= 0.0f))
            sample = -sample;
        if (!(sample <= g_MaxLipSyncSample))
            g_MaxLipSyncSample = sample;
        soldier->lipSyncSum += sample;
    }
    if (!(soldier->lipSyncSamples < samplesPerUpdate)) {
        float average = soldier->lipSyncSum / soldier->lipSyncSamples;
        if (!(average <= g_MaxLipSyncAvg))
            g_MaxLipSyncAvg = average;
        soldier->SetLipsynchBlendWeight(average * scale * blendScaleFactor);
        soldier->lipSyncSamples = 0.0f;
        soldier->lipSyncSum = 0.0f;
    }
    return count;
}
