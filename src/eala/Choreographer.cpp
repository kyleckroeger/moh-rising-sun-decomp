// AI-assisted reconstruction of source/Character/Choreographer.cpp; see docs/Animation.md.
#include "profile.h"
#include <map>
#include "CRC.h"
#include <string.h>
#include <math.h>
#include "CharacterTasks.h"
#include "ResourceTypes.h"
#include "EAGLAnim/RawPoseMath.h"
#include "PlaybackMath.h"

namespace {
// Keeps this choreographer current until all temporary references have been released.
class ChoreoContext {
  public:
    ChoreoContext(EALA::Character::Choreographer *self) { m_pChoreoStack[m_uChoreoStackCount++] = self; }
    ~ChoreoContext() { --m_uChoreoStackCount; }
    static EALA::Character::Choreographer *Current() { return m_pChoreoStack[m_uChoreoStackCount - 1]; }

  private:
    static EALA::Character::Choreographer *m_pChoreoStack[32];
    static unsigned int m_uChoreoStackCount;
};
EALA::Character::Choreographer *ChoreoContext::m_pChoreoStack[32];
unsigned int ChoreoContext::m_uChoreoStackCount = 0;
} // namespace

namespace EALA {
namespace Character {

Choreographer *Choreographer::Current() {
    return ChoreoContext::Current();
}

Choreographer::Choreographer(ChoreographerClient *owner)
    : client(owner), opcodeHandler(0), unknown_14(0), poseModifiers(0) {}

Choreographer::~Choreographer() {}

void Choreographer::AddPoseModifier(PoseModifier *modifier) {
    modifier->next = poseModifiers;
    poseModifiers = modifier;
}

// EAGLAnim::FastQuatBlendF4 with the sign test this unit compiles; the separate copy is inferred.
static inline void BlendRotation(float w, const float *d0, const float *d1, float *out) {
    float dot = d0[0] * d1[0] + d0[1] * d1[1] + d0[2] * d1[2] + d0[3] * d1[3];
    if (!(dot <= 0.0f)) {
        out[0] = w * (d1[0] - d0[0]) + d0[0];
        out[1] = w * (d1[1] - d0[1]) + d0[1];
        out[2] = w * (d1[2] - d0[2]) + d0[2];
        out[3] = w * (d1[3] - d0[3]) + d0[3];
    } else {
        out[0] = d0[0] - w * (d1[0] + d0[0]);
        out[1] = d0[1] - w * (d1[1] + d0[1]);
        out[2] = d0[2] - w * (d1[2] + d0[2]);
        out[3] = d0[3] - w * (d1[3] + d0[3]);
    }

    float s = 1.0f / sqrtf(out[0] * out[0] + out[1] * out[1] + out[2] * out[2] + out[3] * out[3]);

    out[0] *= s;
    out[1] *= s;
    out[2] *= s;
    out[3] *= s;
}

static inline void BlendTranslation(float weight, const float *from, float *output) {
    output[0] = weight * (output[0] - from[0]) + from[0];
    output[1] = weight * (output[1] - from[1]) + from[1];
    output[2] = weight * (output[2] - from[2]) + from[2];
}

void Choreographer::EvalPose(float time) {
    ChoreoContext context(this);
    bool evaluated = false;
    ContextMap::iterator it = contexts.begin();
    ContextMap::iterator end = contexts.end();
    for (; it != end; ++it) {
        const Skeleton::Partition *partition = it->first;
        if (!partition)
            partition = &GetClient()->GetSkeleton()->wholeBody;

        const float rate = 8.0f;
        if (it->second.enabled && !(it->second.weight >= 1.0f))
            it->second.weight += time * rate;
        if (!it->second.enabled && !(it->second.weight <= 0.0f))
            it->second.weight -= time * rate;
        if (!(it->second.weight <= 1.0f))
            it->second.weight = 1.0f;
        if (!(it->second.weight >= 0.0f))
            it->second.weight = 0.0f;
        if (it->second.weight == 0.0f)
            continue;

        bool blend = it->second.weight < 1.0f;
        unsigned int count = 0;
        int indices[70];
        float previous[70][12];
        if (blend) {
            unsigned int bones = GetClient()->GetSkeleton()->boneCount;
            const EAGLAnim::BoneMask *mask = partition->GetMask();
            for (int i = 0; i < bones; ++i) {
                if (mask->GetBone(i)) {
                    // The index is saved, but both copies use the packed record number.
                    indices[count] = i;
                    int size = 12 * sizeof(float); // One packed pose record.
                    memcpy(previous[count], (char *)PoseBuffer::Output() + count * size, size);
                    ++count;
                }
            }
        }
        evaluated = true;
        Skeleton::Partition::SetCurrent(partition);
        current = it->second.iterator;
        it->second.iterator->Evaluate(time, PoseBuffer::Output());
        current = Resource::Pointer<StateIterator>();

        if (blend) {
            float weight = 1.0f - it->second.weight;
            for (unsigned int i = 0; i < count; ++i) {
                // The target writes contiguous output records, even for a sparse mask.
                float *output = PoseBuffer::Output() + 12 * i;
                BlendRotation(weight, &previous[i][4], &output[4], &output[4]);
                BlendTranslation(weight, &previous[i][8], &output[8]);
            }
        }
    }

    Skeleton *skeleton = GetClient()->GetSkeleton();
    if (evaluated) {
        float *pose = PoseBuffer::Output();
        for (PoseModifier *modifier = poseModifiers; modifier; modifier = modifier->next)
            modifier->ModifyPose(time, pose);
        ApplyMotion();
        skeleton->StorePose(pose);
    }
    GetClient()->UpdateAnimCallback(time);
}

void Choreographer::SetState(const char *name, EALA::Task *done, float blend,
                             const Skeleton::Partition *partition) {
    ChoreoContext context(this);
    char file[256];
    strcpy(file, name);
    char *stateName = file;
    char *substate = strchr(stateName, ':');
    if (substate) {
        *substate++ = 0;
        if (*substate == ':')
            *substate++ = 0;
    }
    Resource::Pointer<State> state = State::Load(stateName);
    if (!state) {
        DebugMsg("Choreographer could not find the following state:\n");
        DebugMsg("\t%s\n", stateName);
    }
    unsigned int index = state->GetSubstateIndex(substate);
    ContextMap::iterator it = contexts.find(partition);
    if (it == contexts.end()) {
        Resource::Pointer<StateIterator> task = StateIterator::Alloc(state, index, 0);
        Context entry;
        entry.iterator = task;
        entry.done = done;
        entry.enabled = 1;
        // A flagged partition skips this store, leaving the stack word untouched.
        if (!partition || !partition->field_28)
            entry.weight = 1.0f;
        contexts[partition] = entry;
    } else {
        it->second.iterator->Set(state, index, blend);
    }
}

void Choreographer::SetAuthoredTransitionState(const char *name) {
    ChoreoContext context(this);
    if (name && *name)
        authoredState = State::Load(name);
    else
        authoredState = 0;
}

void Choreographer::SetAuthoredTransitionState(Resource::Pointer<State> &state) { authoredState = state; }

Resource::Pointer<State> Choreographer::GetAuthoredTransitionState() { return authoredState; }

void Choreographer::Enable(Skeleton::Partition *partition) {
    ContextMap::iterator found = contexts.find(partition);
    if (found != contexts.end())
        (*found).second.enabled = 1;
}

void Choreographer::Disable(Skeleton::Partition *partition) {
    ContextMap::iterator found = contexts.find(partition);
    if (found != contexts.end())
        (*found).second.enabled = 0;
}

void Choreographer::SetOpcodeHandler(Opcode::Handler *handler) { opcodeHandler = handler; }

const EAGLAnim::BoneMask *Choreographer::GetBoneMask() {
    const Skeleton::Partition *partition = Skeleton::Partition::GetCurrent();
    if (!partition)
        return 0;
    return *partition == GetClient()->GetSkeleton()->wholeBody ? 0 : partition->GetMask();
}

static inline void AxisRotation(COORD4 &result, const COORD3 &axis, float angle) {
    float length = sqrtf(axis.x * axis.x + axis.y * axis.y + axis.z * axis.z);
    angle *= 0.5f;
    float s = sinf(angle) / length;
    result.x = s * axis.x;
    result.y = s * axis.y;
    result.z = s * axis.z;
    result.w = cosf(angle);
}
void Choreographer::ApplyMotion() {
    int joint = GetClient()->GetSkeleton()->GetJointIndex(Skeleton::TYPE_JOINT_0);
    float *root = PoseBuffer::Output() + joint * 12;
    COORD4 &rotation = *(COORD4 *)(root + 4);

    COORD3 translation;
    {
        COORD3 offset = {};
        offset.x = root[8];
        offset.y = root[9];
        offset.z = root[10];
        translation = offset;
    }

    COORD3 forward = {1, 0, 0}, rotated;
    Rotate(rotated, forward, rotation);
    float angle = atan2f(rotated.y, rotated.x);
    GetClient()->MoveTo(translation, angle);

    // Transfer the translation and yaw to the client, leaving only the residual rotation.
    root[8] = 0.0f;
    root[9] = 0.0f;
    root[10] = 0.0f;
    COORD3 axis = {0, 0, 1};
    COORD4 inverse;
    AxisRotation(inverse, axis, -angle);
    COORD4 original;
    original.x = rotation.x;
    original.y = rotation.y;
    original.z = rotation.z;
    original.w = rotation.w;
    Product(rotation, inverse, original);
}

void Choreographer::HandleMessage() {
    ContextMap::iterator it = contexts.begin();
    ContextMap::iterator end = contexts.end();
    for (; it != end; ++it) {
        ContextMap::value_type &entry = *it;
        if ((StateIterator *)entry.second.iterator == (StateIterator *)current && entry.second.done)
            entry.second.done->Execute();
    }
}

void Choreographer::HandleOpcode(Opcode &opcode) {
    if (opcodeHandler)
        opcodeHandler->Execute(opcode);
}

void Choreographer::HandleRotation(float rotation) { GetClient()->SetRotation(rotation); }

void Choreographer::HandleCycleEnd() { GetClient()->OnCycleEnd(); }

void Choreographer::HandleAnimDuration(float duration) { GetClient()->StartAnimCallback(duration); }

ChoreographerClient *Choreographer::GetClient() { return client; }

} // namespace Character
} // namespace EALA
