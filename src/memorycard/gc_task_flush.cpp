// AI-assisted reconstruction; see docs/research/card-tasks.md.
#include "RealmcTaskUpdate.h"
namespace Realmc {
void GCInterface::UpdateTaskFlush() {
    int status = 1;
    if (!mpDriver->FlushWriteBuffer((OpenFileDescriptor *)mTaskFlush.args[0]))
        status = 0;
    mTaskFlush.manager->EndTask(&mTaskFlush);
    if (mTaskFlush.enable) mTaskMsg.Set(20, status);
}
}
