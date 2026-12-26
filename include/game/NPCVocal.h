// AI-assisted voice scheduling view from GR8E69. Field names are inferred.
// See docs/research/audio-scheduling.md.
#ifndef GAME_NPC_VOCAL_H
#define GAME_NPC_VOCAL_H
#ifndef GAME_WHOLE_FILE
#pragma interface
#endif
#include "DwiContainers.h"
#include "../game-containers/TargetTypes.h"
#include "SceneNode.h"

struct RecentSoundRecord {
    int patch, bankMask;
    float remaining;
    RecentSoundRecord() : patch(-1), bankMask(0), remaining(0.0f) {}
};

class NPCVocalData {
  public:
    WeakPtr<ISceneNode, 8> object;
    unsigned int handle;
    float gate;
    int type;
    int counting;

    NPCVocalData() : handle(0), gate(0.0f), type(0), counting(0) {}
    NPCVocalData(const NPCVocalData &);
    NPCVocalData &operator=(const NPCVocalData &);
    void DecrementObjGate(float);
};

class NPCVocalMan {
  public:
    typedef dwi::list<NPCVocalData>::iterator Iterator;
    typedef dwi::list<RecentSoundRecord>::iterator RecentIterator;
    dwi::list<NPCVocalData> playing;
    int paused; // +0x44
    dwi::list<RecentSoundRecord> recent;

    NPCVocalMan();
    int GetVocalTypePlaying(const void *) const;
    int HasVocalPlayedRecently(int, int);
    void AddOrReplaceVocal(const NPCVocalData &, RecentSoundRecord *);
    void RemoveVocal(unsigned int, int);
    void RemoveVocal(void *, int);
    void Update(float);
    void StartGateCountdown(unsigned int);
};

void ResolveBankMask(int &);
extern NPCVocalMan g_npcVocalMan;
typedef char VocalDataSizeCheck[sizeof(NPCVocalData) == 40 ? 1 : -1];
typedef char VocalManagerSizeCheck[sizeof(NPCVocalMan) == 112 ? 1 : -1];
#endif
