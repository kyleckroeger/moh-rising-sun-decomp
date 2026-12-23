// AI-assisted reconstruction; see docs/research/card-tasks.md.
#include "RealmcTaskUpdate.h"
namespace Realmc {
void GCInterface::UpdateTaskGetCardInfo() {
    int bytes = 0, files = 0;
    int status = 1;
    if (!mpDriver->GetFreeCardSpace(mTaskGetCardInfo.card, &bytes, &files))
        status = 0;
    if (mTaskGetCardInfo.enable) {
        mTaskMsg.Set(9, status);
        mTaskMsg.freeBytes = bytes;
        mTaskMsg.freeFiles = files;
    }
    mTaskGetCardInfo.manager->EndTask(&mTaskGetCardInfo);
}
}
