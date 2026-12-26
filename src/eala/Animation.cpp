// AI-assisted reconstruction of source/Character/Animation.cpp; see docs/Animation.md.
#define EALA_RESOURCE_COPY
#include "profile.h"
#include <map>
#include "CRC.h"
#include <stdio.h>
#include <stdlib.h>
#include "CharacterAnimation.h"
#include "AnimID.h"
#include "CharacterTasks.h"
#include "EAGLAnim/Skeleton.h"

void *TLT_GetAnimationBank();
int TLT_GetAnimationBankSize();

inline void AnimID::Set(const char *name, unsigned int index) {
    this->index = index;
    sscanf(name, "S_0x%08x", &hash);
}

static float MAX_PLAYBACK_RATE = 30.0f;
static EAGLAnim::AnimBank *g_pBank = 0;
float EALA::Character::Animation::ms_fPlaybackRate = MAX_PLAYBACK_RATE;
static EALA::Resource::Pointer<EALA::EAGLLoader> g_hLoader;
static AnimID g_vBankMap[1024];
static unsigned int g_uBankMapSize;

namespace EALA {
namespace Character {

void Animation::Shutdown() {
    g_pBank = 0;
    g_hLoader = 0;
    g_uBankMapSize = 0;
}

} // namespace Character
} // namespace EALA

// Loads the level's animation bank and sorts a table from each animation's name hash to its index.
void Gameloop_LoadLevel_Fixup_Animation() {
    using namespace EALA;
    using namespace EALA::Character;
    void *bank = TLT_GetAnimationBank();
    g_hLoader = EAGLLoader::LoadFromMemory(bank, TLT_GetAnimationBankSize(), 0);
    EAGL::DynamicLoader::Symbol symbol;
    int iterator = 0;
    EAGL::DynamicLoader *loader = g_hLoader->dynamicLoader;
    loader->GetNextSymbol(EAGL::DynamicLoader::AnimBankType, iterator, symbol);
    loader->Release();
    g_pBank = (EAGLAnim::AnimBank *)symbol.data;
    unsigned int count = g_pBank->GetNumAnims();
    for (unsigned int i = 0; i < count; i++) {
        g_vBankMap[g_uBankMapSize].Set(g_pBank->GetAnimName(i), i);
        g_uBankMapSize++;
    }
    qsort(g_vBankMap, g_uBankMapSize, sizeof(AnimID), AnimID::Compare);
}

namespace EALA {
namespace Character {

Resource::Pointer<Animation> Animation::Alloc(unsigned int index, EAGLAnim::AnimBank *bank) {
    if (bank)
        return new ("source/Character/Animation.cpp:192") Animation(bank, index);
    AnimID key = {0, 0};
    key.hash = index;
    AnimID *entry = (AnimID *)bsearch(&key, g_vBankMap, g_uBankMapSize, sizeof(AnimID), AnimID::Compare);
    if (entry)
        return new ("source/Character/Animation.cpp:212") Animation(g_pBank, entry->index);
    return 0;
}

Animation::Animation(EAGLAnim::AnimBank *bank, unsigned int index) : bank(bank), index(index) {
    Encache();
    previous = 0;
    next = m_pHead;
    if (next)
        next->previous = this;
    m_pHead = this;
}

Animation::~Animation() {
    Decache();
    if (previous)
        previous->next = next;
    if (next)
        next->previous = previous;
    if (m_pHead == this)
        m_pHead = next;
}

void Animation::Encache() { fnAnim = bank->NewFnAnim(index); }

void Animation::Decache() {
    if (fnAnim) {
        EAGLAnim::MemoryPoolManager::DeleteFnAnim(fnAnim);
        fnAnim = 0;
    }
}

void Animation::EncacheAll() {
    for (Animation *animation = m_pHead; animation; animation = animation->next)
        animation->Encache();
}

void Animation::DecacheAll() {
    for (Animation *animation = m_pHead; animation; animation = animation->next)
        animation->Decache();
}

float Animation::GetDuration() {
    float length = 0.0f;
    fnAnim->GetLength(length);
    float period = 1.0f / ms_fPlaybackRate;
    return max((length - 1.0f) * period, period * 0.5f);
}

void Animation::GetRootTransform(float *pose, Skeleton *skeleton, float time, COORD3 &translation,
                                 COORD4 &rotation) {
    EAGLAnim::BoneMask mask(false);
    mask.SetAll(true);
    skeleton->GetAnimSkeleton()->GetStillPose(pose, &mask);
    EvalSQT(skeleton, time, pose, &mask);
    GetRootTransform(pose, skeleton, translation, rotation);
}

void Animation::GetRootTransform(float *pose, Skeleton *, COORD3 &translation, COORD4 &rotation) {
    translation.x = pose[8];
    translation.y = pose[9];
    translation.z = pose[10];
    rotation.x = pose[4];
    rotation.y = pose[5];
    rotation.z = pose[6];
    rotation.w = pose[7];
}

void Animation::SetRootTransform(float *pose, Skeleton *, const COORD3 &translation, const COORD4 &rotation) {
    pose[8] = translation.x;
    pose[9] = translation.y;
    pose[10] = translation.z;
    pose[4] = rotation.x;
    pose[5] = rotation.y;
    pose[6] = rotation.z;
    pose[7] = rotation.w;
}

void Animation::EvalSQT(Skeleton *, float time, float *pose, const EAGLAnim::BoneMask *mask) {
    float length;
    fnAnim->GetLength(length);
    float frame = min(time * ms_fPlaybackRate, length - 1.0f);
    fnAnim->EvalSQT(frame, pose, mask);
}

} // namespace Character
} // namespace EALA
