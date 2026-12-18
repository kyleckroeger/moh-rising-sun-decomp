// AI-assisted reconstruction from GR8E69. See docs/Animation.md.
#include "profile.h"
#include "CharacterTasks.h"

namespace EALA {
namespace Character {

Resource::Pointer<MatrixBlend> MatrixBlend::Create(Pointer<State> &state, unsigned int substate, Task *parent,
                                                   const char *rowName, const char *columnName,
                                                   MatrixBlendOperator *op, int count, SubTaskInfo *tasks) {
    return new MatrixBlend(state, substate, parent, rowName, columnName, op, count, tasks);
}

MatrixBlend::MatrixBlend(Pointer<State> &state, unsigned int substate, Task *parent, const char *rowName,
                         const char *columnName, MatrixBlendOperator *op, int count, SubTaskInfo *tasks)
    : Task(state, substate, parent), op(op), rowName(rowName), columnName(columnName), count(count) {
    first = second = third = -1;
    for (unsigned int i = 0; i < this->count; ++i)
        this->tasks[i] = tasks[i];
}

MatrixBlend::~MatrixBlend() {}

int MatrixBlend::Busy() {
    if (first < 0)
        return 1;
    return tasks[0].task->Busy();
}

} // namespace Character
} // namespace EALA
