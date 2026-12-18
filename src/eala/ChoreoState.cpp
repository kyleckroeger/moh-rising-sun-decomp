// AI-assisted reconstruction from GR8E69. See docs/Animation.md.
#include "profile.h"
#include <string.h>
#include "ChoreoContext.h"

namespace EALA {
namespace Character {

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

} // namespace Character
} // namespace EALA
