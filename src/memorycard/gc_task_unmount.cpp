// AI-assisted reconstruction; see docs/research/card-tasks.md.
#include "RealmcTaskUpdate.h"
namespace Realmc {
void GCInterface::UpdateTaskUnmount() {
    int status = 1;
    int result = mpDriver->Unmount(mTaskUnmount.card);
    if (result == 0)
        status = 0;
    else if (result == 3)
        status = 2;
    mTaskUnmount.manager->EndTask(&mTaskUnmount);
    if (mTaskUnmount.enable) mTaskMsg.Set(22, status);
}
}
