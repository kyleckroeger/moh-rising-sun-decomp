// AI-assisted reconstruction from GR8E69; see docs/Observers.md. Original source file: destructor_queue.cpp. IDestructible, and
// the queue of the objects that are marked for destruction.
#include "DestructorQueue.h"

void IDestructible::MarkForDestruction(int count) { CDestructorQueue::Add(*this, count); }

CDestructorQueue *CDestructorQueue::sm_pSingleton = 0;

CDestructorQueue::CDestructorQueue() {}

void CDestructorQueue::Init() {
    sm_pSingleton = new ("source/scene/destructor_queue.cpp:38") CDestructorQueue;
}

void CDestructorQueue::Reset() { sm_pSingleton->entries.clear(); }

void CDestructorQueue::Add(IDestructible &object, int count) {
    CDestructorQueue *q = sm_pSingleton;
    if (q->entries.find(&object) != q->entries.end())
        DebugMsg("Object already added to destructor queue. Ignoring duplicate request.\n");
    else
        q->entries[&object] = count;
}

void CDestructorQueue::Execute() {
    CDestructorQueue *q = sm_pSingleton;
    _STL::map<IDestructible *, int>::iterator it = q->entries.begin(), end = q->entries.end();
    while (it != end) {
        IDestructible *object = it->first;
        int count = it->second - 1;
        if (count <= 0) {
            object->Destroy();
            q->entries.erase(it++);
        } else {
            q->entries[object] = count;
            ++it;
        }
    }
}
