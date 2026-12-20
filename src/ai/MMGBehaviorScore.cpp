// AI-assisted reconstruction from GR8E69. See docs/research/mounted-ai.md.
#include "AIBehavior.h"
#include "TriggerObject.h"
#include "ScriptRuntime.h"
#include "AIFilterGlobal.h"

void BidOnMMG(TriggerObject *, CAIObject *, float);
float CalculateHeuristicForMMG(TriggerObject *, CAIObject *);

int CMountedMachineGunBehavior::UpdateHeuristicScore() {
    if ((cantReach || hitFromBehind) && !(retryTime >= g_aigAIFilterGlobalObject.time))
        hitFromBehind = cantReach = 0;
    if (field44 && !(field3c >= g_aigAIFilterGlobalObject.time))
        field44 = 0;

    float score;
    if (cantReach || hitFromBehind || field44) {
        score = 0.0f;
    } else {
        TriggerObject *trigger;
        if (gunScript)
            trigger = gunScript->nativeObject;
        else
            trigger = ChooseMMGPoint();
        if (trigger) {
            if (forced)
                score = 100.0f;
            else if (DoIOwnMMG(trigger))
                score = ShouldILeaveMMG(aiObject) ? 0.0f : 75.0f;
            else if (!DoIOwnMMG(trigger) && IsMGUsed(trigger))
                score = 0.0f;
            else
                score = CalculateHeuristicForMMG(trigger, aiObject);
        } else {
            score = 0.0f;
        }
        if (bidTrigger) {
            BidOnMMG(bidTrigger, aiObject, 0.0f);
            bidTrigger = 0;
        }
        if (trigger) {
            if (forced) {
                BidOnMMG(trigger, aiObject, 100.0f);
                bidTrigger = trigger;
            } else {
                float bid = CalculateHeuristicForMMG(trigger, aiObject);
                CBehavior *best = aiObject->FindBestBehavior();
                if (!best || best == this || (best && !(best->GetCurrentHeuristicScore() >= bid))) {
                    BidOnMMG(trigger, aiObject, bid);
                    bidTrigger = trigger;
                }
            }
        }
    }
    int changed = 0;
    if (heuristicScore == 0.0f ? score != 0.0f : score == 0.0f)
        changed = 1;
    heuristicScore = score;
    return changed;
}
