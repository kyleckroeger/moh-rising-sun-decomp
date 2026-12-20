// AI-assisted reconstruction from GR8E69. See docs/TriggerObject.md.
#ifndef TRIGGER_PLAYER_START_DISTANCE_H
#define TRIGGER_PLAYER_START_DISTANCE_H
#include "AIBot.h"
#include "TriggerObject.h"

extern "C" float sqrtf(float);
void FindPlayerStarts();
void DebugMsg(const char *, ...);
extern TriggerObject g_pTriggerObjects[];
extern int g_numPlayerStarts;
extern int g_playerStartIndices[20];
extern float g_playerDistances[20];
extern int g_NumBotsCreated, g_NumPlayers, g_bTeamDM;

static const char idName[] __attribute__((section(".rodata.id_name"), aligned(4))) = { 'I', 'D', 0 };
static const float startDistanceLimit = 3.402823466e38f;

static inline float Length(const CVector3 &v) { return sqrtf(v.LengthSquared()); }

static inline void Difference(CVector3 &delta, const CVector3 &p, const CVector3 &position) {
    delta.Set(p.x - position.x, p.y - position.y, p.z - position.z);
}

#endif
