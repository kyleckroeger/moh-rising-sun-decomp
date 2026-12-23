// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "SceneObjects.h"
#include "SceneNode.h"
#include "Weapon.h"
#include "AIBehavior.h"
#include "ScriptTimers.h"

int CCoverpointBehavior::GetCapabilities(ECapability capability) {
    switch (capability) {
    case 6:
        return 1;
    case 10:
        return 1;
    case 2:
    case 3:
        if (arrived)
            return coverPoint->GetStyle() != 4 && coverPoint->GetStyle() != 5;
        break;
    case 1:
        return 1;
    case 7:
        if (arrived)
            return 1;
        break;
    case 5:
        break;
    }
    return 0;
}
