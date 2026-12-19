// AI-assisted reconstruction from GR8E69. See docs/TriggerObject.md.
#ifndef GAME_PROXIMITY_H
#define GAME_PROXIMITY_H
#include "TriggerObject.h"
#include "BSGameObject.h"
#include "SceneNode.h"

// Fields inferred from the masks and the ordered trigger lists in proxtrig.cpp.
struct _PropBSPNode {
    float split;
    void *lower, *upper;
    unsigned char lowerIsLeaf, upperIsLeaf;
};

struct _PropBSPLeaf {
    unsigned int count;
    unsigned short count04, count06, count08, unknown0a;
    float minX, maxX, minY, maxY;
    void *field1c;
    unsigned short *indices; // +0x20
    void *field24, *field28, *field2c;
};

struct _ProximityData {
    unsigned int prior, current;
    const _PropBSPLeaf *priorLeaf, *leaf;
};

void ForceUpdateProximityTriggerStatus(BSGO_Basic *, bool);
unsigned int UpdateProximityTriggerState(BSGO_Basic *, bool, bool, bool);
unsigned int CheckFullTree(CVector3 &, _ProximityData *, bool, bool, bool);
unsigned int CheckLeafsTriggers(const _PropBSPLeaf *, const CVector3 &, _ProximityData *,
                               bool, bool, bool);
extern TriggerObject g_pTriggerObjects[];
extern BPDLightVolume *g_pLightVolumes;
extern CPlayerObject *g_pTriggeringPlayer;
extern int g_bInMultiplayerMode;
int BSSendMessage(unsigned short, BSObject *, TriggerObject *, BSObject *, void *);
void TriggerEnterMessages(BSGO_Basic *, unsigned short, bool);
void TriggerLeaveMessages(BSGO_Basic *, unsigned short, bool);
void TriggerEnterAndLeaveMessages(BSGO_Basic *, bool);
void TriggerActivateMessages(BSGO_Basic *, bool);
void TriggerActivateMessageList(BSGO_Basic *, unsigned short, bool);
void TriggerSpecialCaseEnter(BSGO_Basic *, unsigned short, bool);
void TriggerSpecialCaseExit(BSGO_Basic *, unsigned short, bool);
void UniquePropertyEnterHandler(TriggerObject *, BSGO_Basic *, bool);
#endif
