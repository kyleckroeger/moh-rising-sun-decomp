// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "AIBot.h"
#include "AIFilterGlobal.h"
#include "TriggerObject.h"
#include <string.h>

extern unsigned int g_pNumTriggers;
extern TriggerObject g_pTriggerObjects[];

static inline void Raise(CVector3 &point, float delta) { point.z += delta; }

void CBotMan::SetupCampingPoints() {
    static float CP_HEIGHT_OFFSET = 1.0f;
    unsigned int i;
    campingPointCount = 0;
    lookatCount = 0;
    for (i = 0; i < g_pNumTriggers; ++i) {
        TriggerObject &trigger = g_pTriggerObjects[i];
        if (strcmp(trigger.GetClassName(), "CampingPoint") == 0) {
            CampingPoint &point = campingPoints[campingPointCount];
            trigger.GetPosition(point.position);
            point.group = trigger.GetInt("ID");
            point.type = trigger.GetInt("StandHeight");
            point.lookatCount = 0;
            point.range = 0.0f;
            campingPointCount++;
        }
    }
    for (i = 0; i < g_pNumTriggers; ++i) {
        TriggerObject &trigger = g_pTriggerObjects[i];
        if (strcmp(trigger.GetClassName(), "CampingLookAt") == 0) {
            CampingLookat &target = lookats[lookatCount];
            trigger.GetPosition(target.position);
            target.group = trigger.GetInt("ID");
            target.position.w = trigger.GetFloat("weight");
            lookatCount++;
        }
    }
    for (i = 0; i < campingPointCount; ++i) {
        CampingPoint &point = campingPoints[i];
        CVector3 eye(point.position);
        Raise(eye, CP_HEIGHT_OFFSET);
        for (unsigned int j = 0; j < lookatCount; ++j) {
            CampingLookat &target = lookats[j];
            CVector3 goal(target.position);
            goal.z += CP_HEIGHT_OFFSET;
            if (target.group == point.group || target.group == 255) {
                int blocked = 0;
                if (target.group == 255)
                    blocked = CAIFilterGlobal::CheckVisionLineToEnvironment(eye, goal, 0, 0);
                if (!blocked && point.lookatCount < 8) {
                    point.lookatIndices[point.lookatCount++] = j;
                    float distance = goal.DistanceXY(eye);
                    if (!(distance <= point.range))
                        point.range = distance;
                }
            }
        }
    }
}
