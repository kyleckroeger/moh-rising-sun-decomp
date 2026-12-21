// AI-assisted GR8E69 interface. See docs/research/base-destructors.md.
#ifndef GAME_IREGISTERSERIALIZABLE_H
#define GAME_IREGISTERSERIALIZABLE_H
#pragma interface
class Serializable;
class IRegisterSerializable {
  public:
    virtual void Restore(Serializable *) = 0;
    static void Register(const char *, IRegisterSerializable *);
    static void DoRestore(int, Serializable *);
};
#endif
