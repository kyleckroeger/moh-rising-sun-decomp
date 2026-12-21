// AI-assisted GR8E69 reconstruction. See docs/Behaviors.md.
#include "AIBehavior.h"
#include "AIFilterGlobal.h"
#include "ScriptRuntime.h"

void DebugMsg(const char *, ...);

// CoverPoint.cpp's third cached field. Keep both file-local words
// in original storage, including the guard after the Style and Team guards.
extern int autoAdjustOffset __asm__("auto_adjust_offset.6514");
extern int autoAdjustReady __asm__("_.tmp_2.6515");

void CCoverPoint::FixHeight() {
    TriggerObject *trigger = (TriggerObject *)this;
    if (!autoAdjustReady) {
        autoAdjustOffset = trigger->GetFieldOffset("AutoAdjustToGround");
        autoAdjustReady = 1;
    }
    const float range = 100.0f;
    const float clearance = 0.01f;
    const float minimum = 0.1f;
    if (!*(int *)trigger->GetData(autoAdjustOffset)) return;

    CVector3 position, below, above;
    trigger->GetPosition(position);
    below = position;
    below.z -= range;
    above = position;
    above.z += range;
    if (CAIFilterGlobal::GetCollisionDistLineToEnvironment(above, below, 0, 200.0f) == -1.0f) return;
    const CVector3 &origin = position;
    float z = origin.z;
    float distance = CAIFilterGlobal::GetCollisionDistLineToEnvironment(position, below, 0, range);
    if (distance == -1.0f) {
        float up = CAIFilterGlobal::GetCollisionDistLineToEnvironment(position, above, 0, range);
        if (up == -1.0f || up >= 1.0f) return;
        z += up + clearance;
        DebugMsg("Adjusting coverpoint %d up at %f %f %f to new z of %f\n",
                 trigger->scriptObject->queueIdentity, position.x, position.y, origin.z, z);
        trigger->SetPositionZ(z);
    } else if (!(distance <= minimum || distance >= 1.0f)) {
        z -= distance - clearance;
        DebugMsg("Adjusting coverpoint %d down at %f %f %f to new z of %f\n",
                 trigger->scriptObject->queueIdentity, position.x, position.y, origin.z, z);
        trigger->SetPositionZ(z);
    }
}
