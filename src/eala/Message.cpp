// AI-assisted reconstruction of source/Character/Message.cpp; see docs/Animation.md.
#include "PlacementNew.h"
#include "profile.h"
#include "CharacterOperation.h"
#include "CharacterPool.h"
#include "StaticInitialization.h"

// The original's anonymous namespace is named after Message::ms_cfMaxPoseTime, but the program has neither that symbol nor
// a word for it. So the names are written out here, the constructor call is the function below instead of the compiler's
// own, and the entry that calls it is a file of its own, startup_MessageEntry.cpp.
static unsigned int poolSize __asm__("_54_GLOBAL_.N._Q34EALA9Character7Message.ms_cfMaxPoseTime.size") =
    64 * sizeof(EALA::Character::Message);
extern EALA::Character::PoolAllocator
    messagePool __asm__("_54_GLOBAL_.N._Q34EALA9Character7Message.ms_cfMaxPoseTime.g_allocator");

namespace EALA {
namespace Character {

void *Message::operator new(unsigned int size) {
    return messagePool.Alloc(size);
}

void Message::operator delete(void *p, unsigned int) {
    messagePool.Free(p);
}

Resource::Pointer<Message> Message::Create(Pointer<State> &state, unsigned int substate, Task *parent) {
    return new Message(state, substate, parent);
}

Message::Message(Pointer<State> &state, unsigned int substate, Task *parent)
    : Task(state, substate, parent), sent(0), poseAge(0.0f) {}

void Message::Assign(Pointer<Task> &task) { kept = task; }

int Message::Busy() { return 1; }

void Message::EvalPose(float, float *pose) {
    if (!sent) {
        sent = 1;
        parent->HandleMessage();
    }
    if (pose) {
        if (!(poseAge > 10.0f) && kept.IsValid())
            kept->Evaluate(0.0f, pose);
        else
            Choreographer::Current()->GetClient()->GetSkeleton()->GetStillPose(pose);
    }
}

void Message::Dump(unsigned int depth) {
    DumpPrefix(depth);
    DebugMsg("Message\n");
    if (kept.IsValid())
        kept->Dump(depth + 1);
}

} // namespace Character
} // namespace EALA

static void initialize(int, int) GAME_FILE_INITIALIZER;
static void initialize(int start, int priority) {
    if (priority == 65535 && start) {
        new (&messagePool) EALA::Character::PoolAllocator("Task Pool (Message)", poolSize);
    }
}
