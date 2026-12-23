// AI-assisted reconstruction; see docs/research/card-tasks.md.
#include "RealmcTaskManager.h"
namespace Realmc {
void TaskManager::EndTask(Task *task) {
    stack.Pop(current);
    if (IsPublicTrcTask(task)) publicTasks--;
}
}
