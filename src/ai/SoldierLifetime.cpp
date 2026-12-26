// AI-assisted GR8E69 reconstruction. See docs/Behaviors.md.
#include "AITargeting.h"

CAISoldierObject::CAISoldierObject(void *owner)
    : CAIObject(((CAIFilterObject *)owner)->scriptObject), targetMatchCount(0),
      tactics(&physics, &targeting, this), threatEvaluation(this, &physics, scriptObject),
      follow(&activityZone) {
    filter = (CAIFilterObject *)owner;
    soldierObject = 0;
    snap.SetPhysics(&physics);

    mountedGun.aiObject = this;
    lead.aiObject = this;
    follow.aiObject = this;
    scripted.aiObject = this;
    grenade.aiObject = this;
    polemine.aiObject = this;

    state1Behaviors[0] = &lead;
    state1Behaviors[1] = &follow;
    state1Behaviors[2] = &scripted;
    state1Behaviors[3] = &grenade;
    state1Behaviors[4] = &polemine;
    state1Count = 4;

    state2Behaviors[0] = &lead;
    state2Behaviors[1] = &follow;
    state2Behaviors[2] = &scripted;
    state2Behaviors[3] = &grenade;
    state2Behaviors[4] = &polemine;
    state2Count = 5;

    state3Behaviors[0] = &mountedGun;
    state3Behaviors[1] = &lead;
    state3Behaviors[2] = &follow;
    state3Behaviors[3] = &scripted;
    state3Behaviors[4] = &cover;
    state3Behaviors[5] = &grenade;
    state3Behaviors[6] = &polemine;
    state3Count = 7;

    sword.aiObject = this;
    pistol.aiObject = this;
    rifle.aiObject = this;
    cover.aiObject = this;
    unarmed.aiObject = this;

    state4Behaviors[0] = &mountedGun;
    state4Behaviors[1] = &sword;
    state4Behaviors[2] = &scripted;
    state4Behaviors[3] = &pistol;
    state4Behaviors[4] = &rifle;
    state4Behaviors[5] = &cover;
    state4Behaviors[6] = &grenade;
    state4Behaviors[7] = &unarmed;
    state4Behaviors[8] = &follow;
    state4Behaviors[9] = &polemine;
    state4Count = 10;
}

CAISoldierObject::~CAISoldierObject() {
    if (currentBehavior) {
        currentBehavior->StopBehavior(true);
        currentBehavior->ReleaseResources();
        currentBehavior = 0;
    }
}
