// AI-assisted GR8E69 reconstruction. See docs/Behaviors.md.
#include "AISoldierConstruction.h"

CAISoldierObject::CAISoldierObject(void *owner)
    : CAIObject(((CAIFilterObject *)owner)->scriptObject), targetMatchCount(0),
      tactics(&physics, &targeting, this), threatEvaluation(this, &physics, scriptObject),
      follow(&activityZone) {
    filter = (CAIFilterObject *)owner;
    soldier = 0;
    snap.SetPhysics(&physics);

    mountedGun.SetOwner(this);
    lead.SetOwner(this);
    follow.SetOwner(this);
    scripted.SetOwner(this);
    grenade.SetOwner(this);
    polemine.SetOwner(this);

    state1[0] = &lead;
    state1[1] = &follow;
    state1[2] = &scripted;
    state1[3] = &grenade;
    state1[4] = &polemine;
    state1Count = 4;

    state2[0] = &lead;
    state2[1] = &follow;
    state2[2] = &scripted;
    state2[3] = &grenade;
    state2[4] = &polemine;
    state2Count = 5;

    state3[0] = &mountedGun;
    state3[1] = &lead;
    state3[2] = &follow;
    state3[3] = &scripted;
    state3[4] = &cover;
    state3[5] = &grenade;
    state3[6] = &polemine;
    state3Count = 7;

    sword.SetOwner(this);
    pistol.SetOwner(this);
    rifle.SetOwner(this);
    cover.SetOwner(this);
    unarmed.SetOwner(this);

    state4[0] = &mountedGun;
    state4[1] = &sword;
    state4[2] = &scripted;
    state4[3] = &pistol;
    state4[4] = &rifle;
    state4[5] = &cover;
    state4[6] = &grenade;
    state4[7] = &unarmed;
    state4[8] = &follow;
    state4[9] = &polemine;
    state4Count = 10;
}

inline CAITactics::~CAITactics() {}
inline CAIThreatEvaluation::~CAIThreatEvaluation() {}

CAISoldierObject::~CAISoldierObject() {
    if (currentBehavior) {
        currentBehavior->StopBehavior(true);
        currentBehavior->ReleaseResources();
        currentBehavior = 0;
    }
}
