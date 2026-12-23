// AI-assisted reconstruction from GR8E69, with Medal of Honor: Frontline as a semantic
// reference. Part of the original attachobject.cpp; member names are descriptive.
#include "SceneObjects.h"
#include "CameraShake.h"
#include "ScriptRuntime.h"

// Descriptive helpers; the flag writes go through bool parameters in the original.
static inline void SetMountBlocked(CPlayerObject &player, bool blocked) {
    player.pathBits.mmgBlocked = blocked;
}

static inline void SetPitchWhileMounted(CPlayerObject &player, bool enabled) {
    player.flags.pitchWhileMounted = enabled;
}

int CAttachableObject::DetachObject(ISceneNode *object) {
    int detached = 0;
    for (int i = 0; i < 20; i++) {
        if (children[i] == object) {
            g_scene.IncludeCollision(*(ISceneNode *)this, *children[i]);
            detached = 1;
            if (childTypes[i] == 2) {
                children[i]->AsAnimObject()->SetAttached(false);
            } else if (childTypes[i] == 3) {
                SetMountBlocked(*children[i]->AsPlayerObject(), false);
                children[i]->AsPlayerObject()->field_d48 = 0;
                SetPitchWhileMounted(*children[i]->AsPlayerObject(), true);
                children[i]->AsPlayerObject()->SetHideWeapon(false);
            }
            children[i] = 0;
            childTypes[i] = 0;
            childNodes[i] = 0;
        }
    }
    return detached;
}

void CAttachableObject::DetachAllObjects() {
    for (int i = 0; i < 20; i++) {
        ISceneNode *child = children[i];
        if (child) {
            g_scene.IncludeCollision(*(ISceneNode *)this, *child);
            if (childTypes[i] == 2) {
                child->AsAnimObject()->SetAttached(false);
            } else if (childTypes[i] == 3) {
                SetMountBlocked(*child->AsPlayerObject(), false);
                SetPitchWhileMounted(*child->AsPlayerObject(), true);
                child->AsPlayerObject()->field_d48 = 0;
                child->AsPlayerObject()->SetHideWeapon(false);
            }
            children[i] = 0;
            childTypes[i] = 0;
            childNodes[i] = 0;
        }
    }
}
