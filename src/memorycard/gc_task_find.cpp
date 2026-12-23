// AI-assisted reconstruction; see docs/research/card-tasks.md.
#include "RealmcTaskUpdate.h"
namespace Realmc {
// Inferred: an enumeration of the task's states; its smallest member is zero.
enum FindState { FindState_Start = 0, FindState_First = 10, FindState_Next = 11, FindState_End = 121 };

void GCInterface::UpdateTaskFindFile() {
    GCMessage *found;
    switch ((FindState)mTaskFind.state) {
    case FindState_Start:
        mTaskFind.state = FindState_First;
        mTaskFind.step = 0;
        // Fall through to the first search.
    case FindState_First:
        found = Find(mTaskFind.card, mTaskFind.name, true);
        if (found->result == 11) {
            mTaskFind.state = FindState_End;
            mTaskFind.step = 0;
        } else {
            mTaskFind.value++;
            if (mTaskFind.enable) mTaskMsg = *found;
            mTaskFind.state = FindState_Next;
            mTaskFind.step = 0;
        }
        break;
    case FindState_Next:
        found = Find(mTaskFind.card, mTaskFind.name, false);
        if (found->result == 11) {
            mTaskFind.state = FindState_End;
            mTaskFind.step = 0;
        } else {
            mTaskFind.value++;
            if (mTaskFind.enable) mTaskMsg = *found;
        }
        break;
    case FindState_End:
        mTaskFind.manager->EndTask(&mTaskFind);
        if (mTaskFind.enable) mTaskMsg.Set(12, 0);
        break;
    }
}
}
