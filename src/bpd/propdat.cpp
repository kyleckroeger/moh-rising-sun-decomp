// AI-assisted reconstruction from GR8E69 propdat.cpp: loads the level's property file and its tree, reads the older property
// records by field number or name, and finds player starts and machine guns. See docs/BPD.md and docs/TriggerObject.md.
#include "profile.h"
#include <map>
#include "GameObjects.h"
#include "CRC.h"
#include <math.h>
#include <string.h>
#include "AIBot.h"
#include "AIFilterGlobal.h"
#include "CBuddyLeadBehavior.h"
#include "CMountedMachineGunBehavior.h"
#include "BPD.h"
#include "CQuaternion.h"
#include "Endian.h"
#include "FlexPropDatabase.h"
#include "Light.h"
#include "OffsetPtr.h"
#include "PropertyData.h"
#include "PropertyReaders.h"
#include "Proximity.h"
#include "SceneObjects.h"
#include "ScriptRuntime.h"
#include "ScriptStartup.h"
#include "ScriptTimers.h"
#include "StringTable.h"
#include "TriggerObject.h"

namespace AIPathFinding {
void ImportAreaPathNodeNetwork(BPDHeader *);
}
void *TLT_LoadFileFromLevelBigFile(const char *, int *);
void TLT_CloseFile(void *);
int BSFileGetClass(const char *, BSClass_struct **);
extern int g_NumBotsCreated, g_NumPlayers, g_bTeamDM;

// Sixteen-byte descriptor stride. Member names describe observed uses.
struct LegacyFieldInfo {
    const char *name;
    int type;
    int offset;
    int mask;
};

// Original aggregate name from the template symbols. Only its observed,
// four-byte legacy pointer argument is modeled; other union views are unknown.
union ANY_PROP {
    xyzProperty_Struct *xyz; // Descriptive member name.
};

void *g_pRawPropertyData = 0;
BPDHeader *g_pBPDHeader = 0;
void *g_pPBSPHeader = 0;
_PropBSPNode *g_pPBSPHead = 0;
BPDLightVolume *g_pLightVolumes = 0;
int g_numPlayerStarts = 0;
unsigned int g_pNumTriggers;
TriggerObject g_pTriggerObjects[2000];
MGTriggerEntryView g_pMGTriggerObject[32];
int g_playerStartIndices[20];
float g_playerDistances[20];

void InitAllTriggers();
void ClearMGTriggerObjects();
void FindAllMGPointsInBPDFile();
void PatchUpPropBSPTreeNode(char *, _PropBSPNode *);
void PatchUpPropBSPTreeLeaf(char *, _PropBSPLeaf *);

static inline float Length(const CVector3 &v) { return sqrtf(v.LengthSquared()); }
static inline void Difference(CVector3 &delta, const CVector3 &p, const CVector3 &position) {
    delta.Set(p.x - position.x, p.y - position.y, p.z - position.z);
}

int _LoadPropertyData(MOH_core_Struct *object, int field) {
    float converted[3];
    switch (field) {
    case 0:
        return object->field36;
    case 2:
        return object->field38;
    case 4:
        return object->field35;
    case 5:
        return object->field48;
    case 7:
        return object->field50;
    case 8:
        return object->field2c;
    case 9:
        converted[0] = object->field2e / 16.0f;
        return *reinterpret_cast<int *>(&converted[0]);
    case 10:
        converted[1] = object->field30 / 16.0f;
        return *reinterpret_cast<int *>(&converted[1]);
    case 11:
        converted[2] = object->field32 / 16.0f;
        return *reinterpret_cast<int *>(&converted[2]);
    case 18:
        return object->flag18;
    case 19:
        return object->field3a;
    case 20:
        return object->flag20;
    case 21:
        return object->field3c;
    }
    return 0;
}

int _LoadPropertyData(MOH_mechanic_Struct *object, int field) {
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
        return object->field70;
    case 23:
        return object->field74;
    case 24:
        return object->field71;
    }
    return 0;
}

int _LoadPropertyData(MOH_enemy_Struct *object, int field) {
    float converted[11];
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
        return object->field70;
    case 23:
        return object->field90;
    case 24:
        return object->field71;
    case 25:
        return object->field94;
    case 26:
        return object->field72;
    case 27:
        return object->field98;
    case 28:
        return object->field9c;
    case 29:
        return object->fielda0;
    case 30:
        return object->field73;
    case 31:
        return object->field74;
    case 32:
        return object->field75;
    case 33:
        return object->fielda4;
    case 34:
        return object->fielda8;
    case 35:
        converted[3] = object->field7e / 16.0f;
        return *reinterpret_cast<int *>(&converted[3]);
    case 36:
        converted[4] = object->field80 / 16.0f;
        return *reinterpret_cast<int *>(&converted[4]);
    case 37:
        converted[5] = object->field82 / 16.0f;
        return *reinterpret_cast<int *>(&converted[5]);
    case 38:
        return object->field76;
    case 39:
        return object->field77;
    case 40:
        return object->field78;
    case 41:
        return object->field79;
    case 42:
        return object->field84;
    case 43:
        return object->field7a;
    case 44:
        return object->fieldac;
    case 45:
        converted[6] = object->field86 / 16.0f;
        return *reinterpret_cast<int *>(&converted[6]);
    case 46:
        converted[7] = object->field88 / 16.0f;
        return *reinterpret_cast<int *>(&converted[7]);
    case 47:
        converted[8] = object->field8a / 16.0f;
        return *reinterpret_cast<int *>(&converted[8]);
    case 48:
        converted[9] = object->field8c / 16.0f;
        return *reinterpret_cast<int *>(&converted[9]);
    case 49:
        converted[10] = object->field8e / 16.0f;
        return *reinterpret_cast<int *>(&converted[10]);
    case 50:
        return object->field7b;
    case 51:
        return object->field7c;
    }
    return 0;
}

int _LoadPropertyData(MOH_powerup_Struct *object, int field) {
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
        return object->field70;
    }
    return 0;
}

int _LoadPropertyData(MOH_wayPoint_Struct *object, int field) {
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
        return object->flag22;
    case 23:
        return object->flag23;
    case 24:
        return object->flag24;
    case 25:
        return object->flag25;
    case 26:
        return object->flag26;
    case 27:
        return object->flag27;
    case 28:
        return object->flag28;
    case 29:
        return object->field70 & 1;
    }
    return 0;
}

int _LoadPropertyData(MOH_pathPoint_Struct *object, int field) {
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
    }
    return 0;
}

int _LoadPropertyData(MOH_envMod_Struct *object, int field) {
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
        return object->field70;
    }
    return 0;
}

int _LoadPropertyData(MOH_mechanicEnvMod_Struct *object, int field) {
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
        return object->field70;
    case 23:
        return object->field74;
    case 24:
        return object->field71;
    case 25:
        return object->field78;
    }
    return 0;
}

int _LoadPropertyData(MOH_projectileGenerator_Struct *object, int field) {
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
        return object->field70;
    case 23:
        return object->field90;
    case 24:
        return object->field71;
    case 25:
        return object->field72;
    case 26:
        return object->field74;
    case 27:
        return object->field78;
    case 28:
        return object->field7c;
    case 29:
        return object->field80;
    case 30:
        return object->field94;
    case 31:
        return object->field84;
    case 32:
        return object->field88;
    case 33:
        return object->field8c;
    }
    return 0;
}

int _LoadPropertyData(MOH_projectileGeneratorTarget_Struct *object, int field) {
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
        return object->field70;
    case 23:
        return object->field88;
    case 24:
        return object->field71;
    case 25:
        return object->field72;
    case 26:
        return object->field74;
    case 27:
        return object->field78;
    case 28:
        return object->field7c;
    case 29:
        return object->field80;
    case 30:
        return object->field84;
    }
    return 0;
}

int _LoadPropertyData(MOH_cameraShaker_Struct *object, int field) {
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
        return object->field70;
    case 23:
        return object->field84;
    case 24:
        return object->field71;
    case 25:
        return object->field74;
    case 26:
        return object->field78;
    case 27:
        return object->field7c;
    case 28:
        return object->field80;
    }
    return 0;
}

int _LoadPropertyData(MOH_playerPathController_Struct *object, int field) {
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
        return object->field70;
    case 23:
        return object->field7c;
    case 24:
        return object->field71;
    case 25:
        return object->field72;
    case 26:
        return object->field74;
    case 27:
        return object->field78;
    }
    return 0;
}

int _LoadPropertyData(MOH_animatedLight_Struct *object, int field) {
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
    case 24:
        return object->field70;
    case 25:
        return object->field72;
    }
    return 0;
}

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

void FindPlayerStarts() {
    if (g_numPlayerStarts) return;
    TriggerObject *object = g_pTriggerObjects;
    for (unsigned int i = 0; i < g_pNumTriggers; ++i, ++object) {
        if (object->GetNativeBindingType() == 1 && object->GetChildType() == 0x271bd574) {
            g_playerStartIndices[g_numPlayerStarts++] = i;
            if (g_numPlayerStarts == 20) {
                DebugMsg("Player Starts Limit reached!\n");
                break;
            }
        }
    }
}

bool APlayerStartExistsForSavePoint(int savePoint) {
    TriggerObject *object = g_pTriggerObjects;
    for (unsigned int i = 0; i < g_pNumTriggers; ++i, ++object) {
        if (object->GetNativeBindingType() == 1 && object->GetChildType() == 0x271bd574 &&
            object->GetInt("SavePointID") == savePoint) return true;
    }
    return false;
}

struct PlayerStartView {
    unsigned char unknown_0[0x1f10];
    int last;
};
void RestartPlayer(CPlayerObject *player, bool create, unsigned char team) {
    FindPlayerStarts();
    if (!g_bTeamDM)
        team = 0;
    else
        ++team;
    for (int i = 0; i < g_numPlayerStarts; ++i)
        g_playerDistances[i] = 3.402823466e38f;
    int fallback = -1;
    for (int i = 0; i < g_numPlayerStarts; ++i) {
        int index = g_playerStartIndices[i];
        TriggerObject *start = &g_pTriggerObjects[index];
        CVector3 position;
        start->GetPosition(position);
        if (team == start->GetInt("ID")) {
            fallback = i;
            CVector3 playerPos;
            for (int j = 0; j < g_NumPlayers; ++j) {
                if (g_scene.GetPlayer(j) && g_scene.GetPlayer(j) != player) {
                    ((ISceneNode *)g_scene.GetPlayer(j))->GetPosition(playerPos);
                    CVector3 delta;
                    Difference(delta, playerPos, position);
                    if (!(Length(delta) >= g_playerDistances[i]))
                        g_playerDistances[i] = Length(delta);
                }
            }
            CVector3 botPos;
            for (int j = 0; j < g_NumBotsCreated; ++j) {
                ((ISceneNode *)g_BotMan.bots[j])->GetPosition(botPos);
                CVector3 delta(botPos);
                delta -= position;
                if (!(Length(delta) >= g_playerDistances[i]))
                    g_playerDistances[i] = Length(delta);
            }
        }
    }
    int chosen = -1;
    float best = 0.0f;
    for (int i = 0; i < g_numPlayerStarts; ++i) {
        bool farther = !(g_playerDistances[i] <= best);
        if (farther && !(g_playerDistances[i] >= 3.402823466e38f) && i != ((PlayerStartView *)player)->last) {
            best = g_playerDistances[i];
            chosen = i;
        }
    }
    if (chosen == -1) {
        chosen = fallback;
        DebugMsg("No valid starts found!  Using start (%d) team (%d) ... \n", chosen, team);
    }
    int trigger = g_playerStartIndices[chosen];
    TriggerObject *start = &g_pTriggerObjects[trigger];
    ((PlayerStartView *)player)->last = chosen;
    if (create) {
        CreateObject(start, 0xffff, start->GetNativeBindingType(), start->GetChildType(),
                     (void *)((IMovingSceneNode *)player)->GetPlayerIndex());
    } else {
        CMatrix matrix;
        start->GetMatrix(matrix);
        ((IMovingSceneNode *)player)->SetTMLocalToWorld(matrix);
    }
}

void FindPlayerStartTriggerAndCreatePlayer(int player, unsigned int savePoint) {
    TriggerObject *object = g_pTriggerObjects;
    TriggerObject *match = 0;
    TriggerObject *fallback = 0;
    for (unsigned int i = 0; i < g_pNumTriggers; ++i, ++object) {
        if (object->GetNativeBindingType() == 1 && !match && object->GetChildType() == 0x271bd574 &&
            object->GetInt("SavePointID") == savePoint) {
            if (object->GetInt("ID") == player) {
                match = object;
                break;
            }
            if (!fallback)
                fallback = object;
        }
    }
    if (!match && !fallback && savePoint) {
        DebugMsg("\n");
        DebugMsg("ERROR! No player starts were found that are linked\n");
        DebugMsg("to save point ID %d.  Please add the associated player\n", savePoint);
        DebugMsg("player start(s) or have your level designers do it.\n");
        DebugMsg("\n");
    }
    if (!match)
        match = fallback;
    if (match)
        CreateObject(match, 0xffff, match->GetNativeBindingType(), match->GetChildType(), (void *)player);
}

// Descriptive header prefix: the root's offset is the word at +0x24.
struct PropertyBSPHeaderView {
    unsigned char unknown00[0x24];
    unsigned int rootOffset;
};
void LoadPropBSPTree(char *filename, bool relocated) {
    PropertyBSPHeaderView *header = (PropertyBSPHeaderView *)TLT_LoadFileFromLevelBigFile(filename, 0);
    g_pPBSPHeader = header;
    g_pPBSPHead = (_PropBSPNode *)((char *)header + header->rootOffset);
    if (!relocated)
        PatchUpPropBSPTreeNode((char *)header, g_pPBSPHead);
}

void PatchUpPropBSPTreeNode(char *base, _PropBSPNode *node) {
    unsigned int offset = (unsigned int)node->lower;
    node->lower = base + offset;
    offset = (unsigned int)node->upper;
    node->upper = base + offset;

    if (node->lowerIsLeaf)
        PatchUpPropBSPTreeLeaf(base, (_PropBSPLeaf *)node->lower);
    else
        PatchUpPropBSPTreeNode(base, (_PropBSPNode *)node->lower);
    if (node->upperIsLeaf)
        PatchUpPropBSPTreeLeaf(base, (_PropBSPLeaf *)node->upper);
    else
        PatchUpPropBSPTreeNode(base, (_PropBSPNode *)node->upper);
}

// Each empty list points back to its own pointer slot.
void PatchUpPropBSPTreeLeaf(char *base, _PropBSPLeaf *leaf) {
    unsigned int offset = (unsigned int)leaf->indices;
    unsigned int indexCount = leaf->count;
    leaf->indices = indexCount ? (unsigned short *)(base + offset) : (unsigned short *)&leaf->indices;

    // This entry uses its own offset as the presence test.
    offset = (unsigned int)leaf->field2c;
    leaf->field2c = offset ? (void *)(base + offset) : (void *)&leaf->field2c;

    offset = (unsigned int)leaf->field28;
    unsigned int count06 = leaf->count06;
    leaf->field28 = count06 ? (void *)(base + offset) : (void *)&leaf->field28;

    offset = (unsigned int)leaf->field1c;
    unsigned int count08 = leaf->count08;
    leaf->field1c = count08 ? (void *)(base + offset) : (void *)&leaf->field1c;

    offset = (unsigned int)leaf->field24;
    unsigned int count04 = leaf->count04;
    leaf->field24 = count04 ? (void *)(base + offset) : (void *)&leaf->field24;
}

void FreePropertyMemory() {
    g_aigAIFilterGlobalObject.ShutdownSplinePathManager();
    delete g_pStringTable;
    g_pStringTable = 0;
    FlexPropDatabase::UnloadClasses();
    FlexPropDatabase::UnloadProperties();
    if (g_pPBSPHeader) {
        TLT_CloseFile(g_pPBSPHeader);
        g_pPBSPHeader = 0;
    }
    if (g_pBPDHeader) {
        TLT_CloseFile(g_pBPDHeader);
        g_pBPDHeader = 0;
    }
}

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
                bool close = best <= 10.0f;
                if (!close) {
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

void ClearMGTriggerObjects() {
    MGTriggerEntryView *entry = g_pMGTriggerObject;
    for (int i = 0; i < 32; ++i, ++entry) {
        entry->sourceTrigger = 0;
        entry->positionTrigger = 0;
        entry->unknown08 = 0;
    }
}

void MarkMGAsUsed(TriggerObject *trigger, bool used) {
    if (used)
        trigger->flags.mgUsed = 1;
    else
        trigger->flags.mgUsed = 0;
}

int IsMGUsed(TriggerObject *trigger) { return trigger->flags.mgUsed; }

static inline void SubtractInto(CVector3 &out, const CVector3 &a, const CVector3 &b) {
    out.x = a.x - b.x;
    out.y = a.y - b.y;
    out.z = a.z - b.z;
}
int SearchForClosestMachineGun(ISceneNode *node, float maximumDistance) {
    CVector3 gunPosition, nodePosition, delta;
    float bestDistance = 10000.0f;
    int bestIndex = -1;
    for (unsigned int i = 0; i < 32; ++i) {
        TriggerObject *gun = g_pMGTriggerObject[i].positionTrigger;
        if (gun) {
            node->GetPosition(nodePosition);
            gun->GetPosition(gunPosition);
            SubtractInto(delta, nodePosition, gunPosition);
            float distance = sqrtf(delta.LengthSquared());
            if (!(distance >= bestDistance) && !(distance >= maximumDistance)) {
                bestDistance = distance;
                bestIndex = i;
            }
        }
    }
    return bestIndex;
}

// The fields of the older property records: name, type, byte offset and mask. Types: 0 flag, 1 byte, 2 short, 3 and 4 int,
// 5 float, 6 fixed point with four fraction bits, 7 string, 8 list.
static LegacyFieldInfo s_coreFields[25] = {
    {"eRuntimeBinding", 4, 12, -1},
    {"ProximityType", 2, 44, -1},
    {"Proximity1", 6, 46, -1},
    {"Proximity2", 6, 48, -1},
    {"Proximity3", 6, 50, -1},
    {"Retrigger", 0, 52, 1},
    {"NonVisDestruct", 0, 52, 2},
    {"Team", 1, 53, -1},
    {"TypeFlags", 2, 54, -1},
    {"ID", 2, 56, -1},
    {"RetriggerTime", 2, 58, -1},
    {"NonVisDestructTime", 2, 60, -1},
    {"Script", 7, 64, -1},
    {"Group", 8, 68, -1},
    {"ChildType", 4, 72, -1},
    {"ChildScript", 7, 76, -1},
    {"ChildStartMethod", 3, 80, -1},
    {"IncomingStartState", 3, 80, -1},
    {"szChildStartMethod", 7, 84, -1},
    {"OnPlayerEnterProximity", 8, 88, -1},
    {"OnPlayerExitProximity", 8, 92, -1},
    {"OnEnemyEnterProximity", 8, 96, -1},
    {"OnEnemyExitProximity", 8, 100, -1},
    {"OnActivateByPlayer", 8, 104, -1},
    {"OnActivateByEnemy", 8, 108, -1},
};

static LegacyFieldInfo s_mechanicFields[3] = {
    {"HitPoints", 1, 112, -1},
    {"DumpCount", 1, 113, -1},
    {"Dump", 4, 116, -1},
};

static LegacyFieldInfo s_enemyFields[19] = {
    {"HitPoints", 1, 112, -1},
    {"DumpCount", 1, 113, -1},
    {"Accuracy", 1, 115, -1},
    {"RateOfFire", 1, 116, -1},
    {"TrackingDelay", 1, 117, -1},
    {"Aggression", 1, 119, -1},
    {"Dodge", 1, 120, -1},
    {"ReactionDelay", 1, 121, -1},
    {"PathTraversal", 1, 122, -1},
    {"PathID", 2, 132, -1},
    {"AttackDistance", 6, 138, -1},
    {"Dump", 4, 144, -1},
    {"Uniform", 4, 148, -1},
    {"WeaponSlot1", 4, 152, -1},
    {"WeaponSlot2", 4, 156, -1},
    {"WeaponSlot3", 4, 160, -1},
    {"Gear1", 4, 164, -1},
    {"Gear2", 4, 168, -1},
    {"Head", 4, 172, -1},
};

static LegacyFieldInfo s_powerupFields[1] = {
    {"PowerUpCount", 1, 112, -1},
};

template<class T>
void GetLegacyField(ANY_PROP record, const char *name, T &result,
    bool (*read)(void *, LegacyFieldInfo *, int, const char *, T &)) {
    switch (record.xyz->field0c) {
    case 3:
        if (!read(record.xyz, s_enemyFields, 19, name, result))
            read(record.xyz, s_coreFields, 25, name, result);
        break;
    case 2:
        if (!read(record.xyz, s_mechanicFields, 3, name, result))
            read(record.xyz, s_coreFields, 25, name, result);
        break;
    case 4:
        if (!read(record.xyz, s_powerupFields, 1, name, result))
            read(record.xyz, s_coreFields, 25, name, result);
        break;
    case 1: case 5: case 6: case 7: case 8:
    default:
        read(record.xyz, s_coreFields, 25, name, result);
        break;
    }
}

static bool GetLegacyFieldBool(void *record, LegacyFieldInfo *fields, int count,
    const char *name, bool &result) {
    for (int i = 0; i < count; ++i) {
        if (strcasecmp(name, fields[i].name) == 0) {
            signed char value = *((signed char *)record + fields[i].offset);
            switch (fields[i].type) {
            case 0: result = (value & fields[i].mask) != 0; return true;
            case 1: case 2: case 3: case 4: case 5: case 6: case 7: case 8:
            default: result = false; DebugMsg("Invalid Field type."); return true;
            }
        }
    }
    return false;
}

static bool GetLegacyFieldInt(void *record, LegacyFieldInfo *fields, int count,
    const char *name, int &result) {
    for (int i = 0; i < count; ++i) {
        if (strcasecmp(name, fields[i].name) == 0) {
            char *value = (char *)record + fields[i].offset;
            switch (fields[i].type) {
            case 1: result = *(signed char *)value; return true;
            case 2: result = *(short *)value; return true;
            case 3: case 4: result = *(int *)value; return true;
            case 0: case 5: case 6: case 7: case 8:
            default: result = 0; DebugMsg("Invalid Field type."); return true;
            }
        }
    }
    return false;
}

static bool GetLegacyFieldFloat(void *record, LegacyFieldInfo *fields, int count,
    const char *name, float &result) {
    for (int i = 0; i < count; ++i) {
        if (strcasecmp(name, fields[i].name) == 0) {
            char *value = (char *)record + fields[i].offset;
            switch (fields[i].type) {
            case 5: result = *(float *)value; return true;
            case 6: result = *(short *)value * 0.0625f; return true;
            case 0: case 1: case 2: case 3: case 4: case 7: case 8:
            default: result = 0.0f; DebugMsg("Invalid Field type."); return true;
            }
        }
    }
    return false;
}

static bool GetLegacyFieldString(void *record, LegacyFieldInfo *fields, int count,
    const char *name, const char *&result) {
    for (int i = 0; i < count; ++i) {
        if (strcasecmp(name, fields[i].name) == 0) {
            char *value = (char *)record + fields[i].offset;
            switch (fields[i].type) {
            case 7: result = *(const char **)value; return true;
            case 0: case 1: case 2: case 3: case 4: case 5: case 6: case 8:
            default: result = 0; DebugMsg("Invalid Field type."); return true;
            }
        }
    }
    return false;
}

static bool GetLegacyFieldList(void *record, LegacyFieldInfo *fields, int count,
    const char *name, FlexPropList *&result) {
    for (int i = 0; i < count; ++i) {
        if (strcasecmp(name, fields[i].name) == 0) {
            char *value = (char *)record + fields[i].offset;
            switch (fields[i].type) {
            case 0: case 1: case 2: case 3: case 4: case 5: case 6: case 7:
            default: break;
            case 8: result = *(FlexPropList **)value; return true;
            }
            result = 0;
            DebugMsg("Invalid Field type.");
            return true;
        }
    }
    return false;
}

int TriggerObject::GetFieldOffset(const char *name) const { return properties.flex.GetFieldOffset(GetStringCRC(name)); }

void *TriggerObject::GetData(int offset) const { return properties.flex.GetData(offset); }

int TriggerObject::GetInt(const char *name) const {
    int result = 0;
    if (flags.flexFormat)
        result = properties.flex.GetInt(name);
    else if (properties.legacy->field08 == 4) {
        ANY_PROP legacy;
        legacy.xyz = properties.legacy;
        ::GetLegacyField(legacy, name, result, GetLegacyFieldInt);
    }
    return result;
}

float TriggerObject::GetFloat(const char *name) const {
    float result = 0.0f;
    if (flags.flexFormat)
        result = properties.flex.GetFloat(name);
    else if (properties.legacy->field08 == 4) {
        ANY_PROP legacy;
        legacy.xyz = properties.legacy;
        ::GetLegacyField(legacy, name, result, GetLegacyFieldFloat);
    }
    return result;
}

const char *TriggerObject::GetString(const char *name) const {
    const char *result = 0;
    if (flags.flexFormat)
        result = properties.flex.GetString(name);
    else if (properties.legacy->field08 == 4) {
        ANY_PROP legacy;
        legacy.xyz = properties.legacy;
        ::GetLegacyField(legacy, name, result, GetLegacyFieldString);
    }
    return result;
}

bool TriggerObject::GetBool(const char *name) const {
    bool result = false;
    if (flags.flexFormat)
        result = properties.flex.GetBool(name);
    else if (properties.legacy->field08 == 4) {
        ANY_PROP legacy;
        legacy.xyz = properties.legacy;
        ::GetLegacyField(legacy, name, result, GetLegacyFieldBool);
    }
    return result;
}

int TriggerObject::GetCRC(const char *name) const { return GetEnum(name); }

void GetBaseName(const char *source, char *destination) {
    const char *back = strrchr(source, '\\');
    if (!back)
        back = source;
    else
        ++back;
    const char *forward = strrchr(source, '/');
    if (!forward)
        forward = source;
    else
        ++forward;
    if (forward > back)
        back = forward;
    strcpy(destination, back);
    char *dot = strchr(destination, '.');
    if (dot)
        *dot = 0;
}

int TriggerObject::GetEnum(const char *name) const {
    int result = 0;
    if (flags.flexFormat) {
        if (properties.flex.GetFieldType(name) == 2) {
            result = GetStringCRC(properties.flex.GetString(name));
        } else if (properties.flex.GetFieldType(name) == 8) {
            char base[256];
            GetBaseName(properties.flex.GetString(name), base);
            result = GetStringCRC(base);
        } else {
            result = properties.flex.GetEnum(name);
        }
    } else if (properties.legacy->field08 == 4) {
        ANY_PROP legacy;
        legacy.xyz = properties.legacy;
        ::GetLegacyField(legacy, name, result, GetLegacyFieldInt);
    }
    return result;
}

FlexPropList *TriggerObject::GetList(const char *name) const {
    FlexPropList *result = 0;
    if (flags.flexFormat)
        result = properties.flex.GetList(name);
    else if (properties.legacy->field08 == 4) {
        ANY_PROP legacy;
        legacy.xyz = properties.legacy;
        ::GetLegacyField(legacy, name, result, GetLegacyFieldList);
    }
    return result;
}

bool TriggerObject::HasField(const char *name) const {
    if (flags.flexFormat)
        return properties.flex.IsFieldValid(GetStringCRC(name));
    return true;
}

void TriggerObject::GetPosition(CVector3 &position) const {
    if (flags.flexFormat) {
        properties.flex.GetPosition(position);
    } else {
        xyzProperty_Struct *legacy = properties.legacy;
        position.Set(legacy->field10, legacy->field14, legacy->field18);
    }
}

// Descriptive inline helpers; no original constructor names are claimed.
static inline void SetLegacyRotation(CQuaternion &q, float x, float y, float z, float w) {
    q.w = w;
    q.x = x;
    q.y = y;
    q.z = z;
}
void TriggerObject::GetForward(CVector3 &result) const {
    CMatrix matrix;
    properties.flex.GetMatrix(matrix);
    result = matrix.GetFront();
}

void TriggerObject::GetMatrix(CMatrix &result) const {
    if (flags.flexFormat)
        properties.flex.GetMatrix(result);
    else {
        xyzProperty_Struct *record = properties.legacy;
        CQuaternion rotation;
        SetLegacyRotation(rotation, record->field20, record->field24, record->field28, record->field1c);
        CVector3 position;
        position.Set(record->field10, record->field14, record->field18);
        rotation.GetMatrix(result);
        result.SetPos(position);
    }
}

void TriggerObject::SetPositionZ(float z) { properties.flex.SetPositionZ(z); }

void TriggerObject::GetRotationMatrix(CMatrix &result) const {
    if (flags.flexFormat) {
        properties.flex.GetMatrix(result);
        CVector3 position;
        position.Set(0, 0, 0);
        result.SetPos(position);
    } else {
        xyzProperty_Struct *record = properties.legacy;
        CQuaternion rotation;
        SetLegacyRotation(rotation, record->field20, record->field24, record->field28, record->field1c);
        rotation.GetMatrix(result);
    }
}

int TriggerObject::GetNativeBindingType() const {
    if (flags.flexFormat) {
        if (properties.flex.IsFieldValid("eRuntimeBinding"))
            return properties.flex.GetEnum("eRuntimeBinding");
        return 0;
    }
    switch (properties.legacy->field0c) {
    case 0: return 0;
    case 1: return 0;
    case 2: return 1;
    case 8: return 2;
    case 3: return 3;
    case 4: return 4;
    case 5: return 5;
    case 6: return 0;
    case 7: return 0;
    case 13: return 6;
    default: return 0;
    }
}

int TriggerObject::GetChildType() const {
    if (flags.flexFormat)
        return GetEnum("ChildType");
    return ((MOH_core_Struct *)properties.legacy)->field48;
}

int TriggerObject::GetID() const {
    if (flags.flexFormat)
        return properties.flex.GetInt("ID");
    return ((MOH_core_Struct *)properties.legacy)->field38;
}

const char *TriggerObject::GetScript() const {
    if (flags.flexFormat) {
        if (properties.flex.GetFieldType("TriggerClass") == 2)
            return properties.flex.GetString("TriggerClass");
        return properties.flex.GetClassName();
    }
    return ((MOH_core_Struct *)properties.legacy)->field40;
}

const char *TriggerObject::GetChildScript() const {
    if (flags.flexFormat) {
        if (properties.flex.GetFieldType("TriggerClass") == 2)
            return properties.flex.GetClassName();
        return 0;
    }
    return ((MOH_core_Struct *)properties.legacy)->field4c;
}

int TriggerObject::GetLegacyField(int field) const { return LoadPropertyData(properties.legacy, field); }

const char *TriggerObject::GetClassName() const {
    if (flags.flexFormat)
        return properties.flex.GetClassName();
    return 0;
}

int TriggerObject::IsAnimatedLight() const {
    if (!flags.flexFormat)
        return properties.legacy->field0c == 13;
    return 0;
}

int FindBotRespawn(CBotObject *bot, CMatrix &matrix) {
    FindPlayerStarts();
    for (int i = 0; i < g_numPlayerStarts; ++i)
        g_playerDistances[i] = 3.402823466e38f;
    int team = ((IMovingSceneNode *)bot)->GetTeam();
    if (!g_bTeamDM)
        team = 0;
    else
        ++team;
    for (int i = 0; i < g_numPlayerStarts; ++i) {
        TriggerObject *start = &g_pTriggerObjects[g_playerStartIndices[i]];
        CVector3 position;
        start->GetPosition(position);
        if (team == start->GetInt("ID")) {
            CVector3 playerPos;
            for (int j = 0; j < g_NumPlayers; ++j) {
                ((ISceneNode *)g_scene.GetPlayer(j))->GetPosition(playerPos);
                CVector3 delta;
                Difference(delta, playerPos, position);
                if (!(Length(delta) >= g_playerDistances[i]))
                    g_playerDistances[i] = Length(delta);
            }
            CVector3 botPos;
            for (int j = 0; j < g_NumBotsCreated; ++j) {
                if (g_BotMan.bots[j] != bot) {
                    ((ISceneNode *)g_BotMan.bots[j])->GetPosition(botPos);
                    CVector3 delta = botPos;
                    delta -= position;
                    if (!(Length(delta) >= g_playerDistances[i]))
                        g_playerDistances[i] = Length(delta);
                }
            }
        }
    }
    float best = 0.0f;
    int chosen = -1;
    for (int i = 0; i < g_numPlayerStarts; ++i) {
        if (!(g_playerDistances[i] <= best) && !(g_playerDistances[i] >= 3.402823466e38f) && i != bot->field1ec0) {
            best = g_playerDistances[i];
            chosen = i;
        }
    }
    int ok;
    if (chosen != -1) {
        DebugMsg("Spawning at start %d with closest distance %.2f \n", chosen, best);
        g_pTriggerObjects[g_playerStartIndices[chosen]].GetMatrix(matrix);
        bot->field1ec0 = chosen;
        ok = 1;
    } else {
        ok = 0;
    }
    return ok;
}

void EndianSwap(BPDHeader &value) {
    ChangeEndian(value.field00);
    ChangeEndian(value.field04);
    ChangeEndian(value.field08);
    ChangeEndian(value.lightPatternCount);
    ChangeEndian(value.pointCount);
    ChangeEndian(value.objectCount);
    ChangeEndian(value.classLayoutCount);
    ChangeEndian(value.lightVolumeCount);
    ChangeEndian(value.areaCount);
    ChangeEndian(value.bspCount);
    ChangeEndian(value.nodeCount);
    ChangeEndian(value.pathCount);
    ChangeEndian(value.animatedLightCount);
    ChangeEndian(value.stringCount);
    // All three calls occur in the original routine.
    ChangeEndian(value.field24);
    ChangeEndian(value.field24);
    ChangeEndian(value.field24);
    ChangeEndian(value.points);
    ChangeEndian(value.objects);
    ChangeEndian(value.classLayouts);
    ChangeEndian(value.lightVolumes);
    ChangeEndian(value.areas);
    ChangeEndian(value.bsp);
    ChangeEndian(value.nodes);
    ChangeEndian(value.paths);
    ChangeEndian(value.pointerTable);
    ChangeEndian(value.strings);
    ChangeEndian(value.lightPatterns);
    ChangeEndian(value.animatedLights);
}

void EndianSwap(xyzProperty_Struct &value) {
    ChangeEndian(value.field00);
    ChangeEndian(value.field04);
    ChangeEndian(value.field08);
    ChangeEndian(value.field0c);
    ChangeEndian(value.field10);
    ChangeEndian(value.field14);
    ChangeEndian(value.field18);
    ChangeEndian(value.field1c);
    ChangeEndian(value.field20);
    ChangeEndian(value.field24);
    ChangeEndian(value.field28);
}

void EndianSwap(MOH_core_Struct &value) {
    ChangeEndian(value.field2c);
    ChangeEndian(value.field2e);
    ChangeEndian(value.field30);
    ChangeEndian(value.field32);
    ChangeEndian(value.field36);
    ChangeEndian(value.field38);
    ChangeEndian(value.field3a);
    ChangeEndian(value.field3c);
    ChangeEndian(value.field40);
    ChangeEndian(value.field44);
    ChangeEndian(value.field48);
    ChangeEndian(value.field4c);
    ChangeEndian(value.field50);
    ChangeEndian(value.field54);
    ChangeEndian(value.field58);
    ChangeEndian(value.field5c);
    ChangeEndian(value.field60);
    ChangeEndian(value.field64);
    ChangeEndian(value.field68);
}

void EndianSwap(MOH_mechanic_Struct &value) {
    EndianSwap(value.core);
    ChangeEndian(value.field74);
}

void EndianSwap(MOH_enemy_Struct &value) {
    EndianSwap(value.core);
    ChangeEndian(value.field7e);
    ChangeEndian(value.field80);
    ChangeEndian(value.field82);
    ChangeEndian(value.field84);
    ChangeEndian(value.field86);
    ChangeEndian(value.field88);
    ChangeEndian(value.field8a);
    ChangeEndian(value.field8c);
    ChangeEndian(value.field8e);
    ChangeEndian(value.field90);
    ChangeEndian(value.field94);
    ChangeEndian(value.field98);
    ChangeEndian(value.field9c);
    ChangeEndian(value.fielda0);
    ChangeEndian(value.fielda4);
    ChangeEndian(value.fielda8);
    ChangeEndian(value.fieldac);
}

void EndianSwap(MOH_mechanicEnvMod_Struct &value) {
    EndianSwap(value.core);
    ChangeEndian(value.field74);
    ChangeEndian(value.field78);
}

void EndianSwap(MOH_animatedLight_Struct &value) {
    EndianSwap(value.core);
    ChangeEndian(value.field72);
    ChangeEndian(value.colours);
    ChangeEndian(value.times);
}

void EndianSwap(BPDLightVolume &value) {
    ChangeEndian(value.planeCount);
    ChangeEndian(value.lightCount);
    ChangeEndian(value.priority);
    ChangeEndian(value.planes);
    ChangeEndian(value.lights);
    ChangeEndian(value.maximum[0]);
    ChangeEndian(value.maximum[1]);
    ChangeEndian(value.maximum[2]);
    ChangeEndian(value.minimum[0]);
    ChangeEndian(value.minimum[1]);
    ChangeEndian(value.minimum[2]);
}

void EndianSwapList(unsigned long *values) {
    ChangeEndian(values[0]);
    for (int i = 1; i <= values[0]; ++i)
        ChangeEndian(values[i]);
}
