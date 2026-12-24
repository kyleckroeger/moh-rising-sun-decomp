// AI-assisted GR8E69 reconstruction. See docs/research/card-tasks.md.
#include "RealmcTaskManager.h"

namespace Realmc {
// The retail assertion has no side effects. The predicate is inferred from
// IsPublicTrcTask and StartTask. Only the null test survives optimization.
static inline void TrcAssert(bool) {}

void TaskManager::TrcSingletonAssert(Task *task) {
    if (task && task->id >= 1 && task->id <= 7)
        TrcAssert(task != current);
}
}
