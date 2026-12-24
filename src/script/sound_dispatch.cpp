// AI-assisted reconstruction from GR8E69. See docs/Script.md.
#include "Moh3SoundEvents.h"

inline PositionSoundEmitter::PositionSoundEmitter() { x = 0.0f; y = 0.0f; z = 0.0f; }
inline PositionSoundEmitter::~PositionSoundEmitter() {}
inline SceneNodeSoundEmitter::SceneNodeSoundEmitter() {}

int SendSoundEvent(void *data, ISceneNode *node, CVector3 &position) {
    PositionSoundEmitter fixed;
    SceneNodeSoundEmitter attached;
    SoundEmitter *source;
    if (node) {
        attached.SetSceneNode(node);
        source = &attached;
    } else {
        fixed.SetPosition(position);
        source = &fixed;
    }
    int result = 0;
    switch (*(int *)data) {
    case 1: {
        GunshotSoundEvent event((const AEMS_GUNSHOT *)data);
        event.emitter = source;
        result = event.SendEvent();
        break;
    }
    case 3: {
        ProjImpactSoundEvent event((const AEMS_PROJIMPACTEVENT *)data);
        event.emitter = source;
        result = event.SendEvent();
        break;
    }
    case 4: {
        OpCodesSoundEvent event((const AEMS_OPCODESEVENT1 *)data);
        event.emitter = source;
        result = event.SendEvent();
        break;
    }
    case 6: {
        ReloadSoundEvent event((const AEMS_RELOADEVENT1 *)data);
        event.emitter = source;
        result = event.SendEvent();
        break;
    }
    case 7:
        break;
    case 8:
    case 15: {
        AiVocalsSoundEvent event((const AEMS_AIVOCALSEVENT1 *)data);
        event.emitter = source;
        result = event.SendEvent();
        break;
    }
    case 14:
        break;
    case 16: {
        VehicleMvmtSoundEvent event((const AEMS_VEHICLEMOVEMENTEVENT *)data);
        event.SetEmitter(source);
        result = event.SendEvent();
        break;
    }
    }
    return result;
}

int UpdateSoundEvent(void *data, int handle) {
    switch (*(int *)data) {
    case 1: {
        GunshotSoundEvent event((const AEMS_GUNSHOT *)data);
        event.UpdateEvent(handle);
        break;
    }
    case 3: {
        ProjImpactSoundEvent event((const AEMS_PROJIMPACTEVENT *)data);
        event.UpdateEvent(handle);
        break;
    }
    case 4: {
        OpCodesSoundEvent event((const AEMS_OPCODESEVENT1 *)data);
        event.UpdateEvent(handle);
        break;
    }
    case 6: {
        ReloadSoundEvent event((const AEMS_RELOADEVENT1 *)data);
        event.UpdateEvent(handle);
        break;
    }
    case 7:
        break;
    case 8:
    case 15: {
        AiVocalsSoundEvent event((const AEMS_AIVOCALSEVENT1 *)data);
        event.UpdateEvent(handle);
        break;
    }
    case 14:
        break;
    case 16: {
        VehicleMvmtSoundEvent event((const AEMS_VEHICLEMOVEMENTEVENT *)data);
        event.UpdateEvent(handle);
        break;
    }
    }
    return 0;
}

int EndSoundEvent(void *data, int handle) {
    switch (*(int *)data) {
    case 1: {
        GunshotSoundEvent event((const AEMS_GUNSHOT *)data);
        event.EndEvent(handle);
        break;
    }
    case 3: {
        ProjImpactSoundEvent event((const AEMS_PROJIMPACTEVENT *)data);
        event.EndEvent(handle);
        break;
    }
    case 4: {
        OpCodesSoundEvent event((const AEMS_OPCODESEVENT1 *)data);
        event.EndEvent(handle);
        break;
    }
    case 6: {
        ReloadSoundEvent event((const AEMS_RELOADEVENT1 *)data);
        event.EndEvent(handle);
        break;
    }
    case 7:
        break;
    case 8:
    case 15: {
        AiVocalsSoundEvent event((const AEMS_AIVOCALSEVENT1 *)data);
        event.EndEvent(handle);
        break;
    }
    case 14:
        break;
    case 16: {
        VehicleMvmtSoundEvent event((const AEMS_VEHICLEMOVEMENTEVENT *)data);
        event.EndEvent(handle);
        break;
    }
    }
    return 0;
}

#include "ScriptBuiltins.h"
#include "ScriptRuntime.h"
#include "TriggerObject.h"
#include "SoundManager.h"
#include "SceneNode.h"

inline SoundEntryBank::~SoundEntryBank() {}
void GetAEMSStructureValues(int, int *, int *, int *, int *);

void BIFunc_AEMSEvent(int **stack, void *object) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int action = *(*stack - (count - 1));
    int *data = (int *)*(*stack - (count - 2));
    int handle = *(*stack - (count - 3));
    int usePosition = *(*stack - (count - 4));
    float scale = *(float *)(*stack - (count - 6));
    ISceneNode *node = (ISceneNode *)object;
    int result = -12;
    // Construction and destruction are observable even for ignored requests.
    SoundEntryBank bank;
    // Preserve the virtual soldier query. The emitter remains the original
    // scene node even when the query returns a different object.
    object = node ? node->AsSoldierObject() : 0;
    CVector3 position;
    int type = data[0];
    if (action != 4) {
        // The caller must supply a recognized event type with the indexed word.
        int a, index, c, size;
        GetAEMSStructureValues(type, &a, &index, &c, &size);
        int *word = &data[index];
        *word *= scale;
        if (usePosition && !node)
            g_pBSObject->nativeObject->GetPosition(position);
    }
    switch (action) {
    case 0:
    case 1:
        result = SendSoundEvent(data, node, position);
        if (!result)
            result = -1;
        break;
    case 2:
        if (handle > 0)
            result = UpdateSoundEvent(data, handle);
        break;
    case 3:
        if (handle > 0)
            result = EndSoundEvent(data, handle);
        break;
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = result;
}
