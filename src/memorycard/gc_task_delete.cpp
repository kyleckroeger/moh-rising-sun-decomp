// AI-assisted reconstruction; see docs/research/card-tasks.md.
#include "RealmcTaskUpdate.h"
namespace Realmc {
// FileInfo occupies 48 bytes; the driver header models its used prefix.
struct FullFileInfo : FileInfo {
    int text24, text28, unknown2c;
    FullFileInfo() {
        name = 0; size = 0; *(int *)unknown_08 = 0; title = 0; titleLength = 0; comment = 0;
        commentLength = 0; icon = 0; banner = 0; text24 = 0; text28 = 0; unknown2c = 0;
    }
};

void GCInterface::UpdateTaskDelete() {
    FullFileInfo info;
    memset(&info, 0, sizeof(info));
    info.name = mTaskDelete.name;
    int status;
    switch (mpDriver->DeleteFile(mTaskDelete.card, &info)) {
    case 0: status = 0; break;
    case 3: status = 2; break;
    case 5: status = 5; break;
    case 10: status = 8; break;
    case 4: status = 11; break;
    case 12: default: status = 1; break;
    }
    NameTask &task = mTaskDelete;
    task.manager->EndTask(&task);
    if (task.enable) mTaskMsg.Set(15, status);
}
}
