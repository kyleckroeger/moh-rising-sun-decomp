// AI-assisted reconstruction from GR8E69. See docs/TriggerObject.md.
#if defined(DECOMP_COMPARE)
#include "mg_entries.h"

extern unsigned int g_pNumTriggers;
extern TriggerObject g_pTriggerObjects[];
extern void DebugMsg(const char *, ...);

static inline float Z(const CVector3 &p) { return p.z; }

void FindAllMGPointsInBPDFile() {
    TriggerObject *point = g_pTriggerObjects;
    // The original assumes the 32-entry table has room for every accepted pair.
    int count = 0;
    for (unsigned int i = 0; i < g_pNumTriggers; ++i, ++point) {
        if (point->flagBits & 0x10000000) {
            TriggerObject *gun = g_pTriggerObjects;
            float best = 1.0e37f;
            TriggerObject *closest = 0;
            for (unsigned int j = 0; j < g_pNumTriggers; ++j, ++gun) {
                if (gun->GetNativeBindingType() == 1 &&
                    (gun->GetChildType() == GetStringCRC("MG42Gun") ||
                     gun->GetChildType() == GetStringCRC("NpcWpn_type11MG_Gun") ||
                     gun->GetChildType() == GetStringCRC("MG30Cal"))) {
                    CVector3 delta, origin;
                    gun->GetPosition(delta);
                    point->GetPosition(origin);
                    delta -= origin;
                    float distance = delta.LengthSquared();
                    if (!(distance >= best)) {
                        best = distance;
                        closest = gun;
                    }
                }
            }
            if (closest) {
                if (!(best <= 10.0f)) {
                    CVector3 position;
                    point->GetPosition(position);
                    DebugMsg("++++++++++++++++++++++++ START MMG WARNING ++++++++++++++++++++++++\n");
                    DebugMsg("WARNING:  Possible bad waypoint placement at x: %d  y: %d  z: %d\n",
                             (int)position.x, (int)position.y, (int)Z(position));
                    DebugMsg("          Closest machine gun mechanic is %d away\n", (int)best);
                    DebugMsg("          We are going to ignore the waypoint\n");
                    DebugMsg("+++++++++++++++++++++++++ END MMG WARNING +++++++++++++++++++++++++\n");
                } else {
                    g_pMGTriggerObject[count].sourceTrigger = point;
                    g_pMGTriggerObject[count].positionTrigger = closest;
                    ++count;
                }
            }
        }
    }
}
#endif
