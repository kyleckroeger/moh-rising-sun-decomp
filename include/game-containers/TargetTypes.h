// Scoped observer/target operation models; see docs/GameAlgorithms.md.
// ObserverLinkBase, ObserverLink and ObserverHead are
// descriptive reconstruction types, not recovered original class names.
#ifndef MOH_TARGET_CONTAINER_TYPES_H
#define MOH_TARGET_CONTAINER_TYPES_H
#include "../game/CVector3.h"
#include "../game/ObserverTypes.h"
class ISceneNode;
template <class T, int N> class WeakPtr : public IObserver {
  public:
    WeakPtr() {}
    WeakPtr(T *other) { Assign(other); }
    WeakPtr(const WeakPtr &other) { Assign(other.subject); }
    WeakPtr &operator=(const WeakPtr &other) {
        Assign(other.subject);
        return *this;
    }
    WeakPtr &operator=(T *other) {
        Assign(other);
        return *this;
    }
    // Descriptive inline accessors; script spatial callers corroborate these operations.
    operator bool() const { return subject != 0; }
    ISubject *GetSubject() const { return subject; }
    T *Get() const { return static_cast<T *>(subject); }
    T *operator->() const { return static_cast<T *>(subject); }
    virtual void HandleEvent(ISubject *, ESubjectEvent event) {
        if (event & N)
            Assign(0);
    }
};
// One of the players or bots near the crosshair; see CPlayerObject::TargetFind. The name comes from the sort's symbols, the
// member names are inferred.
struct TargetInfo {
    WeakPtr<ISceneNode, 8> node;
    unsigned char flag;
    float distance;
    CVector3 position;
    float GetDistance() const { return distance; }
    bool operator<(const TargetInfo &other) const { return distance < other.distance; }
};

typedef char DestructiblePrefixCheck[sizeof(IDestructible) == 4 ? 1 : -1];
typedef char SubjectStorageCheck[sizeof(ISubject) == 8 ? 1 : -1];
typedef char ObserverStorageCheck[sizeof(IObserver) == 24 ? 1 : -1];
typedef char WeakSceneStorageCheck[sizeof(WeakPtr<ISceneNode, 8>) == 24 ? 1 : -1];
typedef char TargetInfoStorageCheck[sizeof(TargetInfo) == 48 ? 1 : -1];
#endif
