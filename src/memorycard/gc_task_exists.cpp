// AI-assisted reconstruction; see docs/research/card-tasks.md.
#include "RealmcTaskUpdate.h"
namespace Realmc {
void GCInterface::UpdateTaskCardExists() {
    int status = mpDriver->CardExists(mTaskCardExists.card) ? 2 : 0;
    if (mTaskCardExists.enable) {
        mTaskMsg.Set(8, status);
        mTaskMsg.card = mTaskCardExists.card;
    }
    mTaskCardExists.manager->EndTask(&mTaskCardExists);
}
}
