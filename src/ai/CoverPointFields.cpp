// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "AIBehavior.h"
#include "TriggerObject.h"

int CCoverPoint::GetStyle() const {
    const TriggerObject *trigger = (const TriggerObject *)this;
    static int style_offset = trigger->GetFieldOffset("Style");
    return *(int *)trigger->GetData(style_offset);
}

int CCoverPoint::Team() const {
    const TriggerObject *trigger = (const TriggerObject *)this;
    static int team_offset = trigger->GetFieldOffset("Team");
    return *(int *)trigger->GetData(team_offset);
}
