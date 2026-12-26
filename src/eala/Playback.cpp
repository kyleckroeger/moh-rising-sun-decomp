// AI-assisted reconstruction of source/Character/Playback.cpp; see docs/Animation.md.
#include "profile.h"
#include <map>
#include <math.h>
#include "EAGLGCBuffer.h"
#include "EAGLDrawObject.h"
#include "MorphNames.h"
#include "CRC.h"
#include "EAGLAnim/Skeleton.h"
#include "CharacterTasks.h"
#include "PlaybackMath.h"
#include "CharacterPool.h"

namespace {
static unsigned int size = 160 * sizeof(EALA::Character::Playback);
// The compiler makes this symbol's file tag at random, so the original one is spelled out.
static EALA::Character::PoolAllocator g_allocator
    __asm__("_46_GLOBAL_.N.source_Character_Playback.cppUHaaaa.g_allocator") =
        EALA::Character::PoolAllocator("Task Pool (Playback)", size);
} // namespace

namespace EALA {
namespace Character {

static inline void Difference(COORD3 &out, const COORD3 &a, const COORD3 &b) {
    out.x = a.x - b.x;
    out.y = a.y - b.y;
    out.z = a.z - b.z;
}

void *Playback::operator new(unsigned int size) { return g_allocator.Alloc(size); }

void Playback::operator delete(void *p, unsigned int) { g_allocator.Free(p); }

Playback::Playback(Pointer<State> &state, unsigned int substate, Task *parent, unsigned int animation,
                   const char *name, float start, unsigned int loops)
    : Task(state, substate, parent), time(start), cycleTime(0.0f), duration(0.0f), cycleDuration(0.0f),
      loops(loops), animationIndex(animation), name(name), opcodeCount(0), opcodes(0),
      lastOpcodeTime(start), opcodesStarted(0) {
    this->animation = GetState()->Cache(animationIndex);
    cycleDuration = this->animation->GetDuration();
    duration = this->loops * cycleDuration;
    this->parent->HandleAnimDuration(duration);
    Skeleton *skeleton = Choreographer::Current()->GetClient()->GetSkeleton();
    PoseBuffer buffer;
    this->animation->GetRootTransform(buffer.pose, skeleton, 0.0f, startTranslation, startRotation);
    this->animation->GetRootTransform(buffer.pose, skeleton, cycleDuration, endTranslation, endRotation);
    lastTranslation = startTranslation;
    lastRotation = startRotation;
    startInverse = startRotation;
    InvertRotation(startInverse);
    lastInverse = lastRotation;
    InvertRotation(lastInverse);
    COORD4 identity = {};
    identity.w = 1.0f;
    rootDelta = identity;
}

Playback::~Playback() {}

Resource::Pointer<Playback> Playback::Create(Resource::Pointer<State> &state, unsigned int substate, Task *parent,
                                             unsigned int animation, const char *name, float start, unsigned int loops) {
    return new Playback(state, substate, parent, animation, name, start, loops);
}

void Playback::AssignOpcodes(unsigned int count, Opcode *opcodes) {
    opcodeCount = count;
    this->opcodes = opcodes;
    for (unsigned int i = 0; i < opcodeCount && this->opcodes[i].frame == 0; i++)
        CheckForPoseChange(this->opcodes[i]);
}

int Playback::Busy() {
    return duration == 0.0f || !(time + 0.001f >= duration);
}

static inline void Add(COORD3 &out, const COORD3 &a, const COORD3 &b) {
    out.x = a.x + b.x;
    out.y = a.y + b.y;
    out.z = a.z + b.z;
}

void Playback::EvalPose(float step, float *pose) {
    Skeleton *skeleton = Choreographer::Current()->GetClient()->GetSkeleton();
    time += step;
    float phase = cycleTime + step;
    if (!(time < duration)) {
        time = duration;
        phase = cycleDuration;
    }
    // The initial comparison and back edge differ on unordered inputs.
    if (!(phase <= cycleDuration)) {
        do {
            phase -= cycleDuration;
        } while (phase > cycleDuration);
    }
    if (pose) {
        const EAGLAnim::BoneMask *mask = Choreographer::Current()->GetBoneMask();
        EAGLAnim::Skeleton *anim = skeleton->GetAnimSkeleton();
        anim->GetStillPose(pose, mask);
        animation->EvalSQT(skeleton, phase, pose, mask);
        COORD3 translation;
        COORD4 rotation;
        animation->GetRootTransform(pose, skeleton, translation, rotation);
        bool root = !mask || mask->GetBone(0);
        if (root) {
            if (!(phase >= cycleTime)) {
                // Combine the motion remaining at the old end with the new loop prefix.
                parent->HandleCycleEnd();
                COORD3 tail, head;
                COORD4 tailQ, headQ;
                COORD3 delta;
                COORD4 deltaQ, inverse;
                COORD3 relative;
                Difference(tail, endTranslation, lastTranslation);
                Difference(head, translation, startTranslation);
                Product(tailQ, lastInverse, endRotation);
                Product(headQ, startInverse, rotation);
                Add(delta, tail, head);
                Product(deltaQ, tailQ, headQ);
                Product(inverse, rootDelta, startRotation);
                InvertRotation(inverse);
                Rotate(relative, delta, inverse);
                animation->SetRootTransform(pose, skeleton, relative, deltaQ);
                rootDelta = headQ;
            } else {
                COORD3 delta;
                COORD4 deltaQ, inverse;
                COORD3 relative;
                Difference(delta, translation, lastTranslation);
                Product(deltaQ, lastInverse, rotation);
                Product(inverse, rootDelta, startRotation);
                InvertRotation(inverse);
                Rotate(relative, delta, inverse);
                animation->SetRootTransform(pose, skeleton, relative, deltaQ);
                COORD4 next;
                Product(next, rootDelta, deltaQ);
                rootDelta = next;
            }
        }
        lastTranslation = translation;
        lastRotation = rotation;
        lastInverse = lastRotation;
        InvertRotation(lastInverse);
    }
    HandleOpcodes();
    cycleTime = phase;
}

void Playback::Dump(unsigned int depth) {
    DumpPrefix(depth);
    DebugMsg("Playback\n");
}

float Playback::GetAnimDuration() { return duration; }

COORD3 Playback::GetAnimTranslation() {
    COORD3 delta;
    Difference(delta, endTranslation, startTranslation);
    return delta;
}

static inline void Cross(COORD3 &out, const COORD3 &a, const COORD3 &b) {
    out.x = a.y * b.z - a.z * b.y;
    out.y = a.z * b.x - a.x * b.z;
    out.z = a.x * b.y - a.y * b.x;
}

static inline float Dot(const COORD3 &a, const COORD3 &b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

static inline float Angle(const COORD3 &a, const COORD3 &b) {
    COORD3 cross;
    Cross(cross, a, b);
    return atan2f(sqrtf(Dot(cross, cross)), Dot(a, b));
}

float Playback::GetTotalRootZAxisRotation() {
    // The two calls use the same 16-byte stack slot. Only xyz come from the sampled translation.
    union {
        COORD3 translation;
        COORD4 position;
    } root;
    COORD4 rotation;
    PoseBuffer buffer;
    Skeleton *skeleton = Choreographer::Current()->GetClient()->GetSkeleton();
    EAGL::Transform start, end;
    animation->GetRootTransform(buffer.pose, skeleton, 0.0f, root.translation, rotation);
    start.BuildQuatTrans(&rotation, &root.position);
    animation->GetRootTransform(buffer.pose, skeleton, duration, root.translation, rotation);
    end.BuildQuatTrans(&rotation, &root.position);

    COORD3 a;
    {
        COORD3 axis = {};
        axis.x = start.m[0][0];
        axis.y = start.m[0][1];
        a = axis;
    }
    COORD3 b;
    {
        COORD3 axis = {};
        axis.x = end.m[0][0];
        axis.y = end.m[0][1];
        b = axis;
    }
    COORD3 cross;
    float angle = Angle(a, b);
    Cross(cross, a, b);
    if (!(cross.z >= 0.0f)) {
        angle = -angle;
    }
    return angle;
}


void Playback::HandleOpcodes() {
    if (opcodeCount == 0)
        return;
    float now = time;
    if (lastOpcodeTime == now && opcodesStarted)
        return;
    float epsilon = 0.001f;
    float lastPhase = fmodf(lastOpcodeTime + epsilon, cycleDuration);
    float phase = fmodf(now + epsilon, cycleDuration);
    lastPhase = floorf(lastPhase * Animation::ms_fPlaybackRate);
    phase = floorf(phase * Animation::ms_fPlaybackRate);
    int from = (int)lastPhase;
    int to = (int)phase;
    if (to == from && opcodesStarted)
        return;
    if ((unsigned int)from < (unsigned int)to) {
        for (unsigned int i = 0; i < opcodeCount; i++) {
            unsigned int opcodeFrame = opcodes[i].frame;
            if ((opcodeFrame > (unsigned int)from || !opcodesStarted) && opcodeFrame <= (unsigned int)to) {
                CheckForPoseChange(opcodes[i]);
                parent->HandleOpcode(opcodes[i]);
            }
        }
    } else {
        for (unsigned int i = 0; i < opcodeCount; i++) {
            if (opcodes[i].frame > (unsigned int)from || !opcodesStarted) {
                CheckForPoseChange(opcodes[i]);
                parent->HandleOpcode(opcodes[i]);
            }
        }
        if (!(now >= duration) && loops > 1) {
            for (unsigned int i = 0; i < opcodeCount; i++) {
                if (opcodes[i].frame <= (unsigned int)to) {
                    CheckForPoseChange(opcodes[i]);
                    parent->HandleOpcode(opcodes[i]);
                }
            }
        }
    }
    lastOpcodeTime = now;
    opcodesStarted = 1;
}

void Playback::CheckForPoseChange(Opcode &opcode) {
    if (opcode.kind == 51217) {
        SetCorePose(opcode.argument);
        parent->HandlePose(GetCorePose());
    }
}

} // namespace Character
} // namespace EALA
