// AI-assisted reconstruction from GR8E69. See docs/research/mounted-ai.md.
#include "AITargeting.h"
#include "ScriptTimers.h"

unsigned short NoiseTypeToEvent(int);

static inline void Difference(CVector3 &v, const CVector3 &a, const CVector3 &b) {
    v.x = a.x - b.x;
    v.y = a.y - b.y;
    v.z = a.z - b.z;
}

static inline float MagnitudeSquared(const CVector3 &v) {
    float mag = v.x * v.x + v.y * v.y;
    mag += v.z * v.z;
    return mag;
}

void CAIThreatEvaluation::PropagateSoundToMe(int type, float volume, const CVector3 &source, CAIObject *object, bool directed) {
    float range = aiObject->GetHearingDistance() * volume;
    CVector3 separation;
    Difference(separation, physics->position, source);
    if (MagnitudeSquared(separation) >= range * range)
        return;
    CAIThreat::ThreatType kind;
    switch (type) {
    case 48:
        kind = (CAIThreat::ThreatType)2;
        break;
    case 1:
        kind = (CAIThreat::ThreatType)5;
        if (aiObject->IsValidTargetTeam(object->team))
            kind = (CAIThreat::ThreatType)6;
        break;
    case 2:
        kind = (CAIThreat::ThreatType)4;
        break;
    case 3:
        kind = (CAIThreat::ThreatType)3;
        break;
    case 4:
        kind = (CAIThreat::ThreatType)7;
        break;
    // This explicit selector survives as a compare even though it shares the default value.
    case 49:
        kind = (CAIThreat::ThreatType)1;
        break;
    default:
        kind = (CAIThreat::ThreatType)1;
        break;
    }
    static CAIThreat threat;
    threat = CAIThreat(kind, source, object ? object->scriptObject : 0, directed);
    BSRegisterTimerEvent(5, NoiseTypeToEvent(type), scriptObject, &threat, TIMER_KEEP_EARLIER);
    ((CAISoldierObject *)aiObject)->threatEvaluation.AddThreat(threat);
}
