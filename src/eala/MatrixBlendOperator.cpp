// AI-assisted GR8E69 reconstruction. See docs/Animation.md.
#include "profile.h"
#include <vector>
#include "CharacterOperation.h"

namespace EALA {
namespace Character {

Resource::Pointer<Task> MatrixBlendOperator::Eval(Resource::Pointer<State> &state, unsigned int substate,
                                                  Task *parent, int count, Operation::Operand **operands) {
    _STL::vector<MatrixBlend::SubTaskInfo> tasks;
    tasks.reserve(count);
    for (int i = 0; i < count; i++) {
        MatrixBlend::SubTaskInfo info;
        info.x = operands[i]->AsMatrixBlendOperand()->x;
        info.y = operands[i]->AsMatrixBlendOperand()->y;
        info.task = operands[i]->operation->Eval(state, substate, parent);
        tasks.push_back(info);
    }
    const char *row = rowName.text;
    const char *column = columnName.text;
    return MatrixBlend::Create(state, substate, parent, row, column, this, count, &tasks[0]);
}

} // namespace Character
} // namespace EALA
