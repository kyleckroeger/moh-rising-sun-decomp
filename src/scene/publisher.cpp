// AI-assisted reconstruction from GR8E69; see docs/Observers.md. Original source file: publisher.cpp. ISubject and IObserver. The
// split from destructor_queue.cpp, the next file, follows the classes; no symbol marks it.
#include "profile.h"
#include <new>
#include "ObserverTypes.h"

ISubject::~ISubject() { NotifyObservers((ESubjectEvent)8); }

void ISubject::MarkForDestruction(int count) {
    IDestructible::MarkForDestruction(count);
    NotifyObservers((ESubjectEvent)4);
}

IObserver::~IObserver() { Assign(0); }

void ISubject::NotifyObservers(ESubjectEvent e) {
    ObserverLinkBase *node = field_04.next;
    while (node) {
        IObserver *observer = static_cast<ObserverLink *>(node)->owner;
        ObserverLinkBase *next = node->next;
        if (observer)
            observer->HandleEvent(this, e);
        node = next;
    }
}

void ISubject::AddObserver(IObserver *observer) {
    if (observer)
        observer->link.InsertAfter(&field_04.next);
}

void IObserver::HandleEvent(ISubject *, ESubjectEvent) {}
