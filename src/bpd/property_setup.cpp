// AI-assisted GR8E69 reconstruction. The reader and dispatcher adapt CC0
// moh-frontline bsmachin_props.cpp. See docs/research/broad-source-sweep.md.
// The original propdat.cpp places the fog constants immediately before the
// property-type diagnostic and the checkpoint name. See docs/BPD.md.
#include "PropertyReaders.h"
#include "PropertyData.h"
#include "loaders_internal.h"
#include "OffsetPtr.h"
#include "Endian.h"
#include "TriggerObject.h"
#include "Light.h"
#include "StringTable.h"
#include "FlexPropDatabase.h"
#include "ScriptTimers.h"
#include "ScriptRuntime.h"
#include "ScriptStartup.h"

extern TriggerObject g_pTriggerObjects[];
extern int BSFileGetClass(const char *, BSClass_struct **);

int _LoadPropertyData(MOH_fogParams_Struct *object, int field) {
    float converted[3];
    switch (field) {
    case 0:
        return object->core.field36;
    case 2:
        return object->core.field38;
    case 4:
        return object->core.field35;
    case 5:
        return object->core.field48;
    case 7:
        return object->core.field50;
    case 8:
        return object->core.field2c;
    case 9:
        converted[0] = object->core.field2e / 16.0f;
        return *reinterpret_cast<int *>(&converted[0]);
    case 10:
        converted[1] = object->core.field30 / 16.0f;
        return *reinterpret_cast<int *>(&converted[1]);
    case 11:
        converted[2] = object->core.field32 / 16.0f;
        return *reinterpret_cast<int *>(&converted[2]);
    case 18:
        return object->core.flag18;
    case 19:
        return object->core.field3a;
    case 20:
        return object->core.flag20;
    case 21:
        return object->core.field3c;
    case 22:
        return object->field78;
    case 23:
        return object->field7c;
    case 24:
        return object->field70;
    case 25:
        return object->field72;
    case 26:
        return object->field74;
    }
    return 0;
}

int LoadPropertyData(xyzProperty_Struct *object, int field) {
    switch (object->field0c) {
    case 1:
        return _LoadPropertyData(reinterpret_cast<MOH_core_Struct *>(object), field);
    case 2:
        return _LoadPropertyData(reinterpret_cast<MOH_mechanic_Struct *>(object), field);
    case 3:
        return _LoadPropertyData(reinterpret_cast<MOH_enemy_Struct *>(object), field);
    case 4:
        return _LoadPropertyData(reinterpret_cast<MOH_powerup_Struct *>(object), field);
    case 5:
        return _LoadPropertyData(reinterpret_cast<MOH_wayPoint_Struct *>(object), field);
    case 6:
        return _LoadPropertyData(reinterpret_cast<MOH_pathPoint_Struct *>(object), field);
    case 7:
        return _LoadPropertyData(reinterpret_cast<MOH_envMod_Struct *>(object), field);
    case 8:
        return _LoadPropertyData(reinterpret_cast<MOH_mechanicEnvMod_Struct *>(object), field);
    case 9:
        return _LoadPropertyData(reinterpret_cast<MOH_projectileGenerator_Struct *>(object), field);
    case 10:
        return _LoadPropertyData(reinterpret_cast<MOH_projectileGeneratorTarget_Struct *>(object), field);
    case 11:
        return _LoadPropertyData(reinterpret_cast<MOH_cameraShaker_Struct *>(object), field);
    case 12:
        return _LoadPropertyData(reinterpret_cast<MOH_playerPathController_Struct *>(object), field);
    case 13:
        return _LoadPropertyData(reinterpret_cast<MOH_animatedLight_Struct *>(object), field);
    case 14:
        return _LoadPropertyData(reinterpret_cast<MOH_fogParams_Struct *>(object), field);
    }
    return 0;
}

void LoadPropertyBPD(char *filename, bool reset) {
    if (!reset) {
        int size;
        g_pBPDHeader = (BPDHeader *)TLT_LoadFileFromLevelBigFile(filename, &size);
        EndianSwap(*g_pBPDHeader);
        g_pNumTriggers = g_pBPDHeader->animatedLightCount;
        g_pBPDHeader->animatedLights = (void *)((int)g_pBPDHeader + (int)g_pBPDHeader->animatedLights);
        g_pBPDHeader->paths = (BPDPolyPath *)((int)g_pBPDHeader + (int)g_pBPDHeader->paths);
        g_pBPDHeader->lightVolumes = (BPDLightVolume *)((int)g_pBPDHeader + (int)g_pBPDHeader->lightVolumes);
        PatchUpAllPropertyData(g_pBPDHeader);
        g_aigAIFilterGlobalObject.CreateSplinePathManager(g_pBPDHeader, g_pBPDHeader->paths, g_pBPDHeader->pathCount);
        if (g_pBPDHeader->field00 == 13)
            AIPathFinding::ImportAreaPathNodeNetwork(g_pBPDHeader);
        g_pRawPropertyData = g_pBPDHeader->animatedLights;
        g_pLightVolumes = g_pBPDHeader->lightVolumes;
    } else {
        g_pNumTriggers = g_pBPDHeader->animatedLightCount;
        g_aigAIFilterGlobalObject.ResetSplinePathManager(g_pBPDHeader, g_pBPDHeader->paths, g_pBPDHeader->pathCount);
    }
    InitAllTriggers();
    ClearMGTriggerObjects();
    FindAllMGPointsInBPDFile();
    CBuddyLeadBehavior::CacheBuddyLeadTriggers();
    CMountedMachineGunBehavior::DeregisterMMGTriggers();
    CMountedMachineGunBehavior::RegisterMMGTriggers();
}

int PatchUpAllPropertyData(BPDHeader *header) {
    // The header pointers for these records and volumes are already rebased.
    char *begin = (char *)header->animatedLights;
    unsigned int count = header->animatedLightCount;
    char *cursor = begin;
    TriggerObject *object = g_pTriggerObjects;
    if (header->field24) {
        offsetPtr(header->pointerTable, (int)header);
        for (int i = 0; i < header->field24; ++i) {
            void *&entry = header->pointerTable[i];
            ChangeEndian(entry);
            offsetPtr(entry, (int)header);
        }
    }
    if (header->lightPatterns) {
        offsetPtr(header->lightPatterns, (int)header);
        MOH_animatedLight_Struct *pattern = (MOH_animatedLight_Struct *)header->lightPatterns;
        for (int i = 0; i < header->lightPatternCount; ++i, ++pattern) {
            EndianSwap(*(xyzProperty_Struct *)pattern);
            EndianSwap(*pattern);
            offsetPtr(pattern->colours, (int)header);
            offsetPtr(pattern->times, (int)header);
            for (int j = 0; j < pattern->field72; ++j)
                ChangeEndian(pattern->times[j]);
        }
        CLight::Register(header->lightPatterns, header->lightPatternCount);
    }
    if (header->lightVolumes) {
        for (int i = 0; i < header->lightVolumeCount; ++i) {
            BPDLightVolume *volume = &header->lightVolumes[i];
            EndianSwap(*volume);
            if (volume->planeCount > 0) {
                offsetPtr(volume->planes, (int)header);
                for (int j = 0; j < header->lightVolumes[i].planeCount; ++j) {
                    PropPlane4 *plane = &header->lightVolumes[i].planes[j];
                    ChangeEndian(plane->x);
                    ChangeEndian(plane->y);
                    ChangeEndian(plane->z);
                    ChangeEndian(plane->d);
                }
            }
            if (volume->lightCount > 0) {
                offsetPtr(volume->lights, (int)header);
                for (int j = 0; j < header->lightVolumes[i].lightCount; ++j) {
                    BPDLight *light = &header->lightVolumes[i].lights[j];
                    ChangeEndian(light->intensity);
                    ChangeEndian(light->color[0]);
                    ChangeEndian(light->color[1]);
                    ChangeEndian(light->color[2]);
                    ChangeEndian(light->direction[0]);
                    ChangeEndian(light->direction[1]);
                    ChangeEndian(light->direction[2]);
                    ChangeEndian(light->position[0]);
                    ChangeEndian(light->position[1]);
                    ChangeEndian(light->position[2]);
                    ChangeEndian(light->type);
                }
            }
        }
    }
    for (unsigned int i = 0; i < count; ++i, ++object) {
        object->properties.legacy = (xyzProperty_Struct *)cursor;
        EndianSwap(*(xyzProperty_Struct *)cursor);
        switch (object->properties.legacy->field0c) {
        case 0:
            break;
        case 1:
        case 6:
            EndianSwap(*(MOH_core_Struct *)object->properties.legacy);
            PatchUpCore((MOH_core_Struct *)object->properties.legacy);
            break;
        case 2:
            EndianSwap(*(MOH_mechanic_Struct *)object->properties.legacy);
            PatchUpCore((MOH_core_Struct *)object->properties.legacy);
            PatchUpMechanic((MOH_mechanic_Struct *)object->properties.legacy);
            break;
        case 8:
            EndianSwap(*(MOH_mechanicEnvMod_Struct *)object->properties.legacy);
            PatchUpCore((MOH_core_Struct *)object->properties.legacy);
            PatchUpMechEnvMod((MOH_mechanicEnvMod_Struct *)object->properties.legacy);
            break;
        case 3:
            EndianSwap(*(MOH_enemy_Struct *)object->properties.legacy);
            PatchUpCore((MOH_core_Struct *)object->properties.legacy);
            PatchUpEnemy((MOH_enemy_Struct *)object->properties.legacy);
            break;
        case 13:
            EndianSwap(*(MOH_animatedLight_Struct *)object->properties.legacy);
            PatchUpCore((MOH_core_Struct *)object->properties.legacy);
            PatchUpAnimLight((MOH_animatedLight_Struct *)object->properties.legacy, (int)cursor);
            break;
        // Keep the original case bodies separate; their calls share a suffix.
        case 4:
            EndianSwap(*(MOH_core_Struct *)object->properties.legacy);
            PatchUpCore((MOH_core_Struct *)object->properties.legacy);
            break;
        case 5:
            EndianSwap(*(MOH_core_Struct *)object->properties.legacy);
            PatchUpCore((MOH_core_Struct *)object->properties.legacy);
            break;
        case 7:
            EndianSwap(*(MOH_core_Struct *)object->properties.legacy);
            PatchUpCore((MOH_core_Struct *)object->properties.legacy);
            break;
        default:
            if (object->properties.legacy->field0c <= 14) {
                EndianSwap(*(MOH_core_Struct *)object->properties.legacy);
                PatchUpCore((MOH_core_Struct *)object->properties.legacy);
            } else {
                DebugMsg("Unknown property type\n");
            }
            break;
        }
        cursor += object->properties.legacy->field04;
    }
    offsetPtr(header->objects, (int)header);
    offsetPtr(header->classLayouts, (int)header);
    offsetPtr(header->strings, (int)header);
    g_pStringTable = StringTable::Create((char *)header->strings);
    FlexPropDatabase::LoadClasses(header->classLayouts, header->classLayoutCount);
    FlexPropDatabase::LoadProperties(header, header->objects, header->objectCount);
    return cursor - begin;
}

void PatchUpCore(MOH_core_Struct *record) {
    if (record->field58) {
        record->field58 = (unsigned long *)((int)record + (int)record->field58);
        EndianSwapList(record->field58);
    }
    if (record->field5c) {
        record->field5c = (unsigned long *)((int)record + (int)record->field5c);
        EndianSwapList(record->field5c);
    }
    if (record->field60) {
        record->field60 = (unsigned long *)((int)record + (int)record->field60);
        EndianSwapList(record->field60);
    }
    if (record->field64) {
        record->field64 = (unsigned long *)((int)record + (int)record->field64);
        EndianSwapList(record->field64);
    }
    if (record->field44) {
        record->field44 = (unsigned long *)((int)record + (int)record->field44);
        EndianSwapList(record->field44);
    }
    if (record->field68) {
        record->field68 = (unsigned long *)((int)record + (int)record->field68);
        EndianSwapList(record->field68);
    }
    if (record->field40)
        record->field40 = (char *)((int)record + (int)record->field40);
    if (record->field4c)
        record->field4c = (char *)((int)record + (int)record->field4c);
    if (record->field54)
        record->field54 = (char *)((int)record + (int)record->field54);
    if (record->field6c) {
        record->field6c = (unsigned long *)((int)record + (int)record->field6c);
        EndianSwapList(record->field6c);
    }
}
void PatchUpMechanic(MOH_mechanic_Struct *) {}
void PatchUpMechEnvMod(MOH_mechanicEnvMod_Struct *) {}
void PatchUpEnemy(MOH_enemy_Struct *) {}
void PatchUpAnimLight(MOH_animatedLight_Struct *record, int base) {
    offsetPtr(record->colours, base);
    offsetPtr(record->times, base);
    for (int i = 0; i < record->field72; ++i)
        ChangeEndian(record->times[i]);
}

void TriggerObject::Save() {
    TriggerObject *object = g_pTriggerObjects;
    for (unsigned int i = 0; i < g_pNumTriggers; ++i, ++object) {
        if (object->scriptObject)
            BSObjectTriggerEvent(object->scriptObject, 422, 0, 0, true);
    }
}

void TriggerObject::Load() {
    TriggerObject *object = g_pTriggerObjects;
    for (unsigned int i = 0; i < g_pNumTriggers; ++i, ++object) {
        if (object->scriptObject)
            BSObjectTriggerEvent(object->scriptObject, 422, 0, 0, true);
    }
}

int GetTriggerBSObjectMemUsage(int first) {
    TriggerObject *object = g_pTriggerObjects + first;
    int total = 0;
    for (unsigned int i = 0; i < g_pNumTriggers - first; ++i, ++object) {
        const char *script = object->GetScript();
        if (script && *script) total += 48;
    }
    return total;
}

int GetTriggerScriptMemUsage(int first) {
    TriggerObject *object = g_pTriggerObjects + first;
    int total = 0;
    for (unsigned int i = 0; i < g_pNumTriggers - first; ++i, ++object) {
        const char *script = object->GetScript();
        if (script && *script) {
            BSClass_struct *scriptClass;
            BSFileGetClass(script, &scriptClass);
            total += scriptClass->instanceMemorySize;
        }
    }
    return total;
}

void InitAllTriggers() {
    int firstFlex = g_pNumTriggers;
    TriggerObject *object = g_pTriggerObjects;
    for (unsigned int i = 0; i < g_pNumTriggers; ++i, ++object) {
        xyzProperty_Struct *record = object->properties.legacy;
        object->flagBits = 0;
        object->scriptObject = 0;
        if (record->field0c == 13 && !((MOH_core_Struct *)record)->field40)
            CLight::Create(record);
    }
    object = g_pTriggerObjects + firstFlex;
    TriggerObject *newObjects = object;
    g_pNumTriggers += FlexPropDatabase::GetNumProperties();
    FlexProp property;
    for (int i = 0; i < FlexPropDatabase::GetNumProperties(); ++i, ++object) {
        FlexPropDatabase::GetPropertyByIndex(i, property);
        object->properties.flex = property;
        object->flagBits = 0x40000000;
        if (object->GetNativeBindingType() == 5) {
            if (object->GetChildType() == 0x5b607813)
                object->flagBits = (object->flagBits | 0x10000000) & 0xff000000;
        } else if (property.IsA("BuddyLeadCheckpoint")) {
            object->flagBits |= 0x08000000;
        }
    }
    BSUtilSetScriptingSystemState(SCRIPT_SYSTEM_STARTUP);
    BSUtilInitStartupAllocator(GetTriggerScriptMemUsage(firstFlex));
    BSInitBSObjectStartupAllocator(GetTriggerBSObjectMemUsage(firstFlex));
    object = newObjects;
    for (int i = 0; i < FlexPropDatabase::GetNumProperties(); ++i, ++object) {
        const char *script = object->GetScript();
        if (!script || !*script)
            object->scriptObject = 0;
        else
            CreateBSObject(script, &object->scriptObject, 0, object, 0);
    }
    BSUtilSetScriptingSystemState(SCRIPT_SYSTEM_RUNNING);
    object = newObjects;
    for (int i = 0; i < FlexPropDatabase::GetNumProperties(); ++i, ++object) {
        const char *script = object->GetScript();
        if (script && *script)
            BSObjectTriggerEvent(object->scriptObject, 41, 0, 0, true);
    }
}
