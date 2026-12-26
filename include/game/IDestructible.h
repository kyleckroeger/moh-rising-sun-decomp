// AI-assisted scoped reconstruction; see docs/Observers.md.
#ifndef MOH_IDESTRUCTIBLE_H
#define MOH_IDESTRUCTIBLE_H
#ifndef GAME_WHOLE_FILE
#pragma interface
#endif
class IDestructible {
  public:
    virtual void MarkForDestruction(int);
#ifdef GAME_WHOLE_FILE
    virtual ~IDestructible() {}
    virtual void Destroy() {}
#else
    virtual ~IDestructible();
    virtual void Destroy();
#endif
};

#ifndef GAME_WHOLE_FILE
inline IDestructible::~IDestructible() {}
#endif

#endif
