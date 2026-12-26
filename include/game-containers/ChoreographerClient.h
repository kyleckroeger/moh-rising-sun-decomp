// AI-assisted scoped views; see docs/Animation.md. What a choreographer needs of the object it drives. The classes
// stay apart from ResourceTypes.h so that an animated object can derive from them without the containers.
#ifndef MOH_CHOREOGRAPHER_CLIENT_H
#define MOH_CHOREOGRAPHER_CLIENT_H
struct COORD3;
namespace EALA {
namespace Character {
class Skeleton;
class Opcode {
  public:
    unsigned short frame;     // +0x00; compared with the frames a playback passes.
    unsigned short kind;      // +0x02; 51217 sets the core pose.
    unsigned short argument;  // +0x04
    unsigned short field_06;  // +0x06
    unsigned char unknown_08[4];
    class Handler {
      public:
        virtual int Execute(Opcode &) = 0;
    };
};
class ChoreographerClient {
  public:
    virtual void MoveTo(const COORD3 &position, float time);
    virtual Skeleton *GetSkeleton();
    virtual COORD3 GetPosition();
    virtual float GetRotation();
    virtual void SetPosition(const COORD3 &position);
    virtual void SetRotation(const float &rotation);
    virtual void StartAnimCallback(const float &duration);
    virtual void UpdateAnimCallback(const float &time);
    virtual float GetValue(const char *name);
    virtual int EvaluateScript(const char *script, unsigned int size, const char *name);
    virtual void OnLocomotionEnd();
    virtual void OnCycleEnd();
    virtual bool IsLoopingDisabled() const;
};
} // namespace Character
} // namespace EALA
#endif
